"""Capture Dayline release frames in isolated Pebble QEMU processes."""
import atexit
import bz2
from pathlib import Path
import time
from datetime import datetime
import json
import os
import subprocess
import signal
import re
import serial
import sys
from uuid import UUID

import png
from libpebble2.communication import PebbleConnection
from libpebble2.communication.transports.qemu import QemuTransport
from libpebble2.services.appmessage import AppMessageService, Int32
from libpebble2.services.screenshot import Screenshot
from pebble_tool import wait_for_cleanup
from pebble_tool.commands.install import ToolAppInstaller
from pebble_tool.commands.screenshot import ScreenshotCommand

# Capture never modifies the SDK preferences or emulator flash.
atexit.unregister(wait_for_cleanup)

ROOT = Path(__file__).resolve().parents[1]
SDK = Path.home() / 'Library/Application Support/Pebble SDK/SDKs/4.33.1'
UUID_VALUE = UUID(json.loads((ROOT/'watchface/package.json').read_text())['pebble']['uuid'])
TARGETS = {
    'emery': ('pebble-emery', 'cortex-m33', 'mtd'),
    'gabbro': ('pebble-gabbro', 'cortex-m33', 'mtd'),
    'flint': ('pebble-flint', 'cortex-m4', 'mtd'),
    'diorite': ('pebble-silk-bb', 'cortex-m4', 'legacy-mtd'),
    'aplite': ('pebble-bb2', 'cortex-m3', 'legacy-mtd'),
    'basalt': ('pebble-snowy-bb', 'cortex-m4', 'spi'),
    'chalk': ('pebble-s4-bb', 'cortex-m4', 'spi'),
}

class Stream:
    def __init__(self, process):
        self.process = process

    def recv(self, count):
        return self.process.stdout.read1(count)

    def send(self, data):
        self.process.stdin.write(data)
        self.process.stdin.flush()

class SerialStream:
    def __init__(self, device):
        self.port = serial.Serial(device, 115200, timeout=None)

    def recv(self, count):
        first = self.port.read(1)
        return first + self.port.read(min(self.port.in_waiting, count - 1))

    def send(self, data):
        self.port.write(data)


def capture(platform):
    machine, cpu, flash_type = TARGETS[platform]
    firmware = SDK/'sdk-core/pebble'/platform/'qemu'
    output = ROOT/'.tmp/native-final'
    output.mkdir(exist_ok=True)
    flash = output/f'{platform}.bin'
    flash.write_bytes(bz2.decompress((firmware/'qemu_spi_flash.bin.bz2').read_bytes()))
    flash_args = {
        'mtd': ['-drive', f'if=mtd,format=raw,file={flash}'],
        'legacy-mtd': ['-mtdblock', str(flash)],
        'spi': ['-drive', f'if=none,id=spi-flash,format=raw,file={flash}'],
    }
    cmd = [str(SDK/'toolchain/bin/qemu-pebble'), '-display', 'none', '-monitor', 'none',
           '-rtc', 'base=localtime', '-serial', 'null', '-serial', 'pty' if platform == 'aplite' else 'stdio', '-serial', 'null',
           '-kernel', str(firmware/'qemu_micro_flash.bin'), '-machine', machine, '-cpu', cpu,
           *flash_args[flash_type], '-audio', 'driver=none,id=audio0']
    with (output/f'{platform}.log').open('wb') as log, subprocess.Popen(
        cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=log,
        env={**os.environ, 'DYLD_LIBRARY_PATH': str(SDK/'toolchain/lib')},
    ) as proc:
        try:
            time.sleep(7 if platform == "aplite" else 2)
            if proc.poll() is not None:
                raise RuntimeError(f'QEMU exited for {platform}; see {log.name}')
            transport = Stream(proc)
            if platform == 'aplite':
                startup = Path(log.name).read_text(errors='replace')
                candidates = re.findall(r'/dev/ttys?[0-9A-Za-z]+', startup)
                if not candidates:
                    startup = proc.stdout.readline().decode(errors='replace')
                    candidates = re.findall(r'/dev/ttys?[0-9A-Za-z]+', startup)
                transport = SerialStream(candidates[0])
            pebble = PebbleConnection(QemuTransport(socket=transport))
            pebble.run_async()
            print(f'{platform}: connected', flush=True)
            ScreenshotCommand._set_time(pebble, datetime(2026, 11, 30, 14, 30))
            installer = ToolAppInstaller(pebble, str(ROOT/'dist/Dayline-1.0.0.pbw'), quiet=True)
            installer.install()
            time.sleep(1)
            service = AppMessageService(pebble)
            def capture_frame(name):
                rows = Screenshot(pebble).grab_image()
                formatting = ScreenshotCommand()
                formatting.pebble = pebble
                rgba = formatting._roundify(rows)
                png.from_array(rgba, mode='RGBA;8').save(str(output/f'{platform}_{name}.png'))
                return tuple(bytes(row) for row in rows)
            def send(**values):
                keys = json.loads((ROOT/'watchface/build/js/message_keys.json').read_text())
                service.send_message(UUID_VALUE, {keys[key]: Int32(value) for key,value in values.items()})
                time.sleep(.25)
            images = [capture_frame('single-line')]
            for layout, name in [(1, 'four-chapters'), (2, 'day-rail')]:
                send(LAYOUT=layout, DATE=1)
                images.append(capture_frame(name))
            assert len(set(images)) == 3, 'Layouts produced duplicate frames'
            send(BACKGROUND=0xffffff, TEXT=0, ELAPSED=0x0055aa, CURRENT=0xaa5500, REMAINING=0xaaaaaa, INVERT=1)
            recolored = capture_frame('custom')
            assert recolored != images[-1], 'Custom settings did not change frame'
            service.shutdown()
            installer.install()
            time.sleep(.65)
            assert recolored == capture_frame('restored'), 'Settings did not survive reinstalls'
            print(f'{platform}: three layouts, custom colors or invert, persistence verified', flush=True)
        finally:
            proc.terminate()
            proc.wait(timeout=5)

if __name__ == '__main__':
    def timed_out(signum, frame):
        raise TimeoutError("Emulator check exceeded 25 seconds")
    signal.signal(signal.SIGALRM, timed_out)
    for target in sys.argv[1:] or TARGETS:
        signal.alarm(25)
        try:
            capture(target)
        finally:
            signal.alarm(0)
