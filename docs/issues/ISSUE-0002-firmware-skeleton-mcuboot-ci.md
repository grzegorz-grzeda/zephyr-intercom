---
id: ISSUE-0002
title: "Firmware skeleton: MCUboot, SMP over UDP, CI release"
spec: SPEC-0001
status: ready-for-agent
---

# ISSUE-0002: Firmware skeleton: MCUboot, SMP over UDP, CI release

App skeleton copied from zephyr-ha-led: `west.yml` pinned to the same Zephyr revision, sysbuild with MCUboot (swap using offset, downgrade prevention), board overlay with the full SPEC-0001 pin plan, MCUmgr SMP over UDP 1337 (image + OS), health (task watchdog), UART shell. Images signed with own key `zephyr-intercom-fw-signing` (CI secret; never in the repo). GitHub Actions: build on push/PR; tag `v*` → release with signed app, MCUboot, SPDX SBOM, `SHA256SUMS`.

Done when:
- `west build --sysbuild` passes locally and in CI;
- a board boots the signed image; an image signed with the MCUboot dev key is refused;
- an SMP upload over UDP swaps and the new image confirms;
- a test tag produces a release with all listed assets.
