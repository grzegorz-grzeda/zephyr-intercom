---
id: ISSUE-0001
title: "I2S duplex spike on hardware"
spec: SPEC-0001
status: ready-for-human
---

# ISSUE-0001: I2S duplex spike on hardware

Wire INMP441 + MAX98357A + speaker + Talk button to a spare C6 board as in [the spike README](../../spikes/i2s-duplex/README.md) and run the spike. Settles the first open fact of SPEC-0001 before any audio code is written.

Done when:
- the Chime plays clean at power-up (no clicks, no distortion);
- holding the Talk button gives a clear loopback of the own voice, no feedback howl at normal volume;
- stats show no RX/TX errors or DROP lines over 10 min;
- mic level and DC offset noted in the spike README; SPEC-0001 open fact ticked (or a fallback written down if it fails).
