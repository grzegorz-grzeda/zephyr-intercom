---
id: ISSUE-0003
title: "Wi-Fi, setup AP, settings, configuration page"
spec: SPEC-0001
status: ready-for-agent
blocked_by: [ISSUE-0002]
---

# ISSUE-0003: Wi-Fi, setup AP, settings, configuration page

Port zled's `wifi`, `provision`, `web`, `config`, `clock` modules. Settings in NVS. No Wi-Fi stored → open setup AP `intercom-<id>` with captive portal. Configuration page `http://intercom-<mac>.local/` (HTTP Basic admin password, CSRF, login pause, write-only passwords) with zled's fields plus Station name, Peer hostname, Pair key (generate / paste, never shown again), volume, Light bar brightness limit, UDP port. Wi-Fi power save off. SNTP + time zone. Factory reset: Talk button + Knob push held at power-up.

Done when:
- fresh board → setup AP → Wi-Fi joins, reachable at `intercom-<mac>.local`;
- all fields survive reboot and an SMP update;
- Pair key cannot be read back from the page or the shell;
- factory reset clears settings and opens the setup AP;
- power cut and router restart: reconnects without hand steps.
