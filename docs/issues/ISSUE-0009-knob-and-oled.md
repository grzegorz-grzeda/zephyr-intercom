---
id: ISSUE-0009
title: "Knob and OLED"
spec: SPEC-0001
status: ready-for-agent
blocked_by: [ISSUE-0008]
---

# ISSUE-0009: Knob and OLED

Knob through `gpio-qdec` + `gpio-keys` (steps per detent measured on the bought EC11, noted in SPEC-0001). Rotate = volume (stored), short press = Do not disturb, long press reserved. OLED SSD1306 on I2C0 with CFB: Peer name + online, Wi-Fi signal, volume bar, "sending" / "<Peer> speaking", Do not disturb, key mismatch, Peer unreachable; optional clock when idle. Screen off after ~30 s idle, wakes on Knob, Talk or incoming talk.

Done when:
- one detent = one volume step, no skips either direction;
- every screen above reachable and readable from 1 m;
- screen sleeps and wakes as specified.
