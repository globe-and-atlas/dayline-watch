---
generated_by: "OpenAI Codex (gpt-6.2-sol)"
timestamp: "2026-11-29T23:42:48-06:00"
---
# Errors

## 2026-11-30

- Clay select sends strings by default. Pebble C settings accepted only integer tuples, so Layout and Date had to use Clay's integer serialization. The structured settings payload was verified against the generated SDK keys.
- Aplite did not answer the firmware version request over QEMU stdio. A QEMU PTY serial backend restored the connection. The other six targets used stdio. Both paths use project-local flash copies.
