---
id: ISSUE-0007
title: "Pair key: per-packet AEAD and replay protection"
spec: SPEC-0001
status: ready-for-agent
blocked_by: [ISSUE-0006]
---

# ISSUE-0007: Pair key: per-packet AEAD and replay protection

AEAD through PSA Crypto: ChaCha20-Poly1305, or AES-GCM if measurably cheaper on the C6. Header as associated data. Nonce = Station ID + 64-bit counter, never reused across reboots (persisted in blocks or random per-boot prefix). Receiver drops bad tags and packets outside a replay window. Key mismatch is reported to the UI state (shown in ISSUE-0009/0010). Unit tests for nonce handling and the replay window.

Done when:
- wrong Pair key: nothing played, key mismatch state raised;
- replayed capture (tcpdump + resend) is not played;
- nonce never repeats across 100 reboots (test or proof in code review);
- latency target from ISSUE-0006 still met.
