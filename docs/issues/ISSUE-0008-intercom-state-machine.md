---
id: ISSUE-0008
title: "Intercom states: collision, busy, Do not disturb"
spec: SPEC-0001
status: ready-for-agent
blocked_by: [ISSUE-0006]
---

# ISSUE-0008: Intercom states: collision, busy, Do not disturb

One state machine (`idle` / `sending` / `receiving` / `dnd` / `error`) as a pure module with unit tests. Both Talk buttons together → lower Station ID wins, the other plays busy tone and stops. While receiving, own Talk ignored until end packet or 500 ms silence. Do not disturb: incoming talk not played, the sender gets busy tone and a DND flag. Intercom audio interrupts any later non-intercom playback (hook only).

Done when:
- unit tests cover every transition above;
- on two boards: simultaneous press, talk during receive, DND behave as specified.
