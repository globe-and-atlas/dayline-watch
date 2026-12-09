---
generated_by: "OpenAI Codex (gpt-6.2-sol)"
timestamp: "2026-11-29T23:42:48-06:00"
---
# Dayline

Dayline is a native Pebble watchface that shows the day in 48 half-hour intervals. Single Line shows the full day in one row. Four Chapters groups the intervals into six-hour rows. Day Rail shows a vertical timeline and the time until midnight.

[Install Dayline from the Pebble App Store](https://apps.repebble.com/62b87f28d7f04aa48a1f7bef)

The Pebble settings page lets you pick a layout, choose a date format and set the background, text, elapsed, current and upcoming colors. Monochrome watches distinguish intervals by shape and offer an invert switch.

The bundle contains seven native targets covering original Pebble, Steel, Time, Time Steel, Time Round, Pebble 2, 2 Duo, Time 2 and Round 2.

From `watchface/`, run `npm ci` then `pebble build`. The resulting package is `watchface/build/watchface.pbw`. The release gallery and build record are under `release/1.0.0/`.
