---
id: ISSUE-0006
title: "Talk between two Stations over UDP"
spec: SPEC-0001
status: ready-for-agent
blocked_by: [ISSUE-0003, ISSUE-0005]
---

# ISSUE-0006: Talk between two Stations over UDP

Tracer bullet across two boards. `peer` module: mDNS `_intercom._udp`, Peer hostname from settings, keep-alives (Peer online). Packet header (version, Station ID, sequence, flags start/audio/end) over UDP 5004 (configurable). Sender: Talk button held → start, audio frames, end. Receiver: Chime, then voice through a ~60 ms jitter buffer; lost frames → silence. Plaintext in this ticket (bench only); encryption in ISSUE-0007 before any Station is mounted. Shell group `peer`.

Done when:
- hold Talk on A → B plays Chime then voice; release → stops;
- mouth-to-ear latency < 300 ms (clap recorded on both ends);
- 10 min talk without dropouts at bench RSSI; packet loss and late frames counted.
