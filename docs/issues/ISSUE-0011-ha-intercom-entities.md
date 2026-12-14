---
id: ISSUE-0011
title: "Home Assistant intercom entities"
spec: SPEC-0001
status: ready-for-agent
blocked_by: [ISSUE-0004, ISSUE-0008]
---

# ISSUE-0011: Home Assistant intercom entities

Entities from SPEC-0001: Do not disturb `switch`, Volume `number`, Intercom state `sensor` (enum), Peer online `binary_sensor`, Talk `event` (started/ended + direction), Chime `button`, diagnostics with packet loss and late frames of the last talk. No MQTT command may open the microphone or start sending (test that asserts the topic set).

Done when:
- all entities discovered and working in HA;
- DND and volume stay in sync between Knob, page and HA;
- test proves no subscribed topic leads to sending audio.
