# Changelog

All notable changes follow [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and [SemVer 2.0.0](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- SPEC-0001: push-to-talk intercom for two Stations (design decisions, 2026-12-09).
- I2S duplex spike (`spikes/i2s-duplex`): INMP441 + MAX98357A on one ESP32-C6 I2S, chime, push-to-talk loopback, stats.
- SPEC-0001: dedicated Talk button, Knob (rotary encoder with push), OLED, pin plan (2026-12-10).
- SPEC-0001: OLED 0.96" SSD1306, 30 mm arcade Talk button, Light bar (8 × WS2812B) in place of the status LED.
- SPEC-0001: platform as zephyr-ha-led (MCUboot + SMP/UDP, settings, Wi-Fi setup AP, configuration page, MQTT/HA) and proposed Home Assistant entities.
- ISSUE-0001…0013: SPEC-0001 split into tickets.
