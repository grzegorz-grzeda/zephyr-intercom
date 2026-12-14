---
id: ISSUE-0004
title: "MQTT and Home Assistant base"
spec: SPEC-0001
status: ready-for-agent
blocked_by: [ISSUE-0003]
---

# ISSUE-0004: MQTT and Home Assistant base

Port zled's `mqtt_ha`, `fota`, `diag`: MQTT 3.1.1 to the home broker, topics `intercom/<id>/...`, HA discovery, availability (LWT), diagnostics every minute (RSSI, SSID, IP, uptime, reset cause, last time sync), Restart button, update entity with **Install** (HTTP FOTA from HA). New image confirmed only after it reaches the broker. Intercom-specific entities come in ISSUE-0011.

Done when:
- Station appears in HA with availability, diagnostics, Restart and update entities;
- Install from HA updates the Station; an image that can't reach the broker rolls back;
- broker restart: Station comes back online in HA by itself.
