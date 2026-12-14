---
id: ISSUE-0010
title: "Light bar"
spec: SPEC-0001
status: ready-for-agent
blocked_by: [ISSUE-0008, ISSUE-0004]
---

# ISSUE-0010: Light bar

8 × WS2812B through `worldsemi,ws2812-spi` on SPI2 (MOSI GPIO23). Patterns from the SPEC-0001 table (level meters, volume, DND, errors, no Wi-Fi). Brightness capped (default 20 %, setting). HA `light` (JSON schema: RGB, brightness, effects, transition) free while idle; intercom states take over and HA's state returns after.

Done when:
- each SPEC-0001 pattern seen on hardware;
- HA can set colour/brightness when idle; a talk overrides and HA state comes back;
- no flicker on the real wire length (else 74AHCT1G125 fitted and noted);
- current at full allowed brightness measured, USB supply stays stable during talk.
