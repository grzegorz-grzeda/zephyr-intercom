---
id: ISSUE-0005
title: "Audio path on one Station: codec, Chime, loopback"
spec: SPEC-0001
status: ready-for-agent
blocked_by: [ISSUE-0001, ISSUE-0002]
---

# ISSUE-0005: Audio path on one Station: codec, Chime, loopback

`audio` module: one I2S in `I2S_DIR_BOTH`, 16 kHz, 2 × 32-bit slots, mic in left slot → 16-bit mono 20 ms frames; sample rate reconfigurable at runtime (later uses). DC filter, digital volume. IMA ADPCM encode/decode as a pure module with host unit tests (twister `native_sim`). Chime and busy tone generators. Shell group `audio` (loopback raw / through codec, chime, level). Audio thread under the watchdog. Talk button through `gpio-keys`.

Done when:
- codec unit tests pass in CI (round-trip SNR above a set threshold, known vectors);
- `audio loopback codec` sounds clear; ADPCM vs PCM listened to and the choice written into SPEC-0001;
- RAM measured after this build and noted in SPEC-0001 (open fact).
