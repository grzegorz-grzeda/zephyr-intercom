---
id: SPEC-0001
title: Push-to-talk intercom for two Stations
status: draft
release: v0.1.0
created: 2026-12-09
---

# SPEC-0001: Push-to-talk intercom for two Stations

## Problem

Two people in the house are on different floors and want to talk without phones: press a button, speak, the other one hears it at once.

## Solution

Two identical **Stations**, each an ESP32-C6 board with a microphone, a speaker amplifier, a dedicated **Talk button**, a **Knob** (rotary encoder with push) a small **OLED** display and an 8-LED **Light bar**. They talk to each other over the home Wi-Fi, directly (peer-to-peer UDP), with no server.

- **Half-duplex, push-to-talk.** Holding the Talk button sends audio; releasing it stops. The other Station plays a short **Chime** and then the voice at once, with nothing to accept.
- **Encrypted.** Every audio packet is encrypted and authenticated with a **Pair key** shared by the two Stations.
- Network side (Node IDs `iot-12`, `iot-13`, Reservations, Service doc) is recorded in the `home-network` repo, spec 09.

## User stories

1. As either of us, I want to hold a button and speak, so that the other one hears me without picking up a phone.
2. As the listener, I want a short chime before the voice, so that I don't miss the first words.
3. As either of us, I want to see that my Station is connected and when it is sending or receiving, so that I know the other one can hear me.
7. As either of us, I want to turn a knob to set the volume and see it on the screen, so that I don't need the configuration page for everyday use.
4. As the owner, I want nobody else on the LAN to listen in or inject audio, so that the intercom isn't a microphone open to the network.
5. As the owner, I want to update the firmware over Wi-Fi, so that I don't have to take the Stations off the wall.
6. As the owner, I want a Station to recover on its own after a power or Wi-Fi outage, so that it simply works.

## Decisions (owner, 2026-12-09)

| Topic | Decision |
|---|---|
| Mode | Push-to-talk, half-duplex. No echo cancellation needed. |
| On receive | Chime, then voice immediately (walkie-talkie style). No call/accept step. |
| Transport | Peer-to-peer UDP between the two Stations, no server, no MQTT in the audio path. |
| Hardware | ESP32-C6 board + **INMP441** (I2S MEMS mic) + **MAX98357A** (I2S class-D amp; the A variant, standard I2S like the mic; not the left-justified B) + **speaker 8 Ω, 1–2 W, 36–40 mm full-range** + dedicated **Talk button** (30 mm arcade) + **Knob** (EC11-type rotary encoder with push switch) + **OLED** 0.96" 128 × 64 SSD1306 on I2C + **Light bar** (8 × WS2812B stick) (2026-12-10). |
| Power, enclosure | USB 5 V from a wall adapter (≥ 1 A, 2 A preferred), 3D-printed enclosure. Always on. |
| SDK, platform | Zephyr; everything around the audio as in zephyr-ha-led: MCUboot + SMP over UDP, settings, Wi-Fi with setup AP, configuration page, MQTT to Home Assistant with the Light bar as an HA light (owner, 2026-12-10). See Platform below. |
| Security | Pair key (PSK, 256 bit) shared by both Stations; AEAD per packet. |
| Repo | This repo for the firmware; `home-network` for Nodes, Reservations and the Service doc. |

## Platform: as zephyr-ha-led (owner, 2026-12-10)

Everything around the audio works like [zephyr-ha-led](https://github.com/grzegorz-grzeda/zephyr-ha-led) (zled), same board target (`esp32c6_devkitc/esp32c6/hpcore`), same pinned Zephyr revision through `west.yml`. Start by copying zled's modules (`wifi`, `provision`, `web`, `config`, `mqtt_ha`, `fota`, `health`, `clock`, `diag`, `led`) and adapting them; pulling the shared parts into one Zephyr module used by both repos is a later option.

| Feature | As in zled | Intercom specifics |
|---|---|---|
| Bootloader, FOTA | MCUboot via sysbuild (swap using offset), downgrade prevention; MCUmgr SMP over UDP (port 1337, image + OS groups); a new image is confirmed only after it reaches the broker | Signed with an **own key** (Secret reference `zephyr-intercom-fw-signing`), not MCUboot's development key: SMP stays unauthenticated, but only own images boot. Matters more here, because the Station has a microphone and holds the Pair key. |
| Settings | Zephyr settings in NVS, settings shell | Volume, Do not disturb, Peer hostname, Pair key, Light bar state and limits survive reboots and FOTA |
| Wi-Fi, setup | `wifi_credentials` in settings, auto-reconnect, DHCPv4, mDNS name `intercom-<mac>.local`; no Wi-Fi stored → open setup AP `intercom-<id>` with captive portal | Power save off when idle too (mains powered, and lower latency for the first packets) |
| Configuration page | `http://intercom-<mac>.local/`, admin password (HTTP Basic), CSRF protection, login pause, write-only passwords | Plus: Station name, Peer hostname, Pair key (generate here / paste on the Peer; never shown again), volume, Light bar brightness limit, UDP port |
| MQTT, Home Assistant | Zephyr MQTT 3.1.1 to the home Mosquitto broker (`home-network` repo), HA MQTT discovery, availability (LWT), diagnostics every minute, HA update entity with **Install** (HTTP FOTA from HA), Restart button | Entities below |
| Clock | SNTP (DHCP option 42, else `pool.ntp.org`), POSIX time zone | Clock on the OLED when idle (optional, setting) |
| Health | task watchdog on the hardware one | audio thread watched too |
| Shell | UART console groups | plus `audio`, `peer` |
| CI/CD | GitHub Actions build on push/PR; tag `v*` → release with signed app, MCUboot, SPDX SBOM, `SHA256SUMS` | same; signing key as a CI secret |

**Audio is never in MQTT or HA**, and no MQTT command can open the microphone or start sending: only the physical Talk button does. HA sees state and events, not sound.

### Home Assistant entities (proposed)

Topics `intercom/<id>/...`, discovery under `homeassistant/<component>/intercom_<id>_<key>/config`, as in zled.

| Entity | HA type | Notes |
|---|---|---|
| Light bar | `light` (JSON schema: RGB, brightness, effects, transition) | Free for HA while the Station is idle (e.g. night light, notifications); intercom states (sending, receiving, volume, errors) take over for their duration, then HA's state comes back |
| Do not disturb | `switch` | Same as the Knob's short press; lets HA set night hours |
| Volume | `number` 0–100 % | Same as turning the Knob |
| Intercom state | `sensor` (enum) | `idle` / `sending` / `receiving` / `dnd` / `error` |
| Peer online | `binary_sensor` (connectivity) | From the Peer's keep-alives |
| Talk | `event` | `started` / `ended` with direction; for automations (e.g. phone notification when the Peer calls and this Station is in Do not disturb) |
| Chime | `button` | Plays the Chime on this Station (a "come here" call from HA); no microphone involved |
| Firmware | `update` | As zled: installed vs latest release, Install over HTTP |
| Restart | `button` | As zled |
| Diagnostics | `sensor` (diagnostic) | RSSI, SSID, IP, uptime, reset cause, last time sync, packet loss and late frames in the last talk |

Later uses (radio, announcements) would add a `media_player` or TTS path: separate spec.

## Implementation decisions (proposed, to confirm at the start)

- **Audio format:** 16 kHz, 16-bit mono from the INMP441 (24-bit I2S, downshifted). 20 ms frames (320 samples). IMA ADPCM 4:1 on the wire (~64 kbit/s + overhead); raw PCM (256 kbit/s) as fallback if ADPCM sounds poor.
- **Packet:** header (version, Station ID, sequence number, flags: start/audio/end) + ciphertext + tag. AEAD **ChaCha20-Poly1305** (or AES-GCM if faster on the C6) through PSA Crypto; nonce = Station ID + 64-bit counter, never reused (counter persisted in blocks across reboots, or a random per-boot prefix). Receiver drops packets that fail the tag or fall outside a replay window.
- **Peer discovery:** mDNS service `_intercom._udp` with the peer's hostname set on the configuration page; Reservations in DHCP as a backup. UDP port **5004** (configurable).
- **Jitter buffer:** ~60 ms before playback; target mouth-to-ear latency **< 300 ms**. Lost frames replaced by silence.
- **Collision:** if both Talk buttons are pressed together, the Station with the lower Station ID wins; the other one plays a busy tone and stops sending. While a Station receives, its own Talk button is ignored until the end packet or 500 ms of silence.
- **Wi-Fi power save off** while sending/receiving (latency), allowed when idle.
- **Light bar (owner, 2026-12-10):** the owner's 8 × **WS2812B** stick on the front panel replaces the on-board LED as the at-a-glance signal (the OLED sleeps when idle; the board's own LED is hidden in the enclosure and stays unused). Driven by `worldsemi,ws2812-spi` on SPI2 (the C6's one I2S is taken by audio), MOSI on GPIO23. Proposed patterns:

  | State | Light bar |
  |---|---|
  | idle, Peer seen | off, or one LED dim (setting) |
  | sending | green level meter of the own microphone |
  | receiving | blue level meter of the Peer's voice (incoming Chime: short blue sweep) |
  | turning the Knob | volume as 0–8 lit LEDs for ~2 s |
  | Do not disturb | one LED dim red |
  | Peer unreachable / key mismatch | one LED blinking red |
  | no Wi-Fi / setup AP | one LED blinking amber |

  Brightness capped in firmware (start at 20 %, setting on the configuration page): 8 LEDs at full white draw ~0.5 A at 5 V, too much beside the amplifier on USB. 100–470 µF at the stick's 5 V, ~330 Ω in series with DIN.
- **Speaker (2026-12-10):** 8 Ω, 1–2 W, 36–40 mm full-range, neodymium. 8 Ω rather than 4 Ω: about 1.5 W at 5 V is plenty for speech in a room, and peak current from USB stays about half of 4 Ω's (~0.8 A), so Wi-Fi TX bursts don't brown out the C6. Bigger than ~50 mm gains nothing (audio band ends at 8 kHz); below ~28 mm speech sounds thin. Needs a **sealed back chamber** (a few to ~15 cm³, part of the printed enclosure) and a front grille; a speaker in its own plastic box (e.g. 40 × 28 mm with a JST lead) is an easy alternative. 220–470 µF electrolytic at the amp module's VIN.
- **Talk button (owner, 2026-12-10):** a **30 mm arcade button** with a microswitch (28 mm panel hole, ~30–35 mm deep behind the panel: the enclosure must allow for it), no built-in LED (12 V LED versions don't light from 5 V). Microswitch to GND, active low with internal pull-up, debounced through `gpio-keys` (~30 ms); not the board's BOOT button (strapping pin).
- **Knob:** EC11-type rotary encoder with push switch, read through Zephyr's `gpio-qdec` (input subsystem) and `gpio-keys`. Rotate = volume (digital gain, stored in settings); short press = **Do not disturb** on/off (incoming talk is not played, the Peer's screen shows it and its Talk button gets a busy tone); long press (2 s) = menu, reserved for later uses. MAX98357A GAIN pin left open (9 dB). Volume also on the configuration page.
- **OLED (owner, 2026-12-10):** **0.96" 128 × 64 SSD1306**, 4-pin I2C module (address 0x3C), on I2C0, Zephyr `solomon,ssd1306`. Small, so the main states ("<Peer> speaking", Do not disturb) in a large font, details in a small one; drawn with Zephyr's character framebuffer (CFB), not LVGL, to save RAM. Shows: Peer name and online state, Wi-Fi signal, volume bar while turning, "sending" / "<Peer> speaking", Do not disturb, errors (key mismatch, Peer unreachable). Screen off after ~30 s idle (OLED burn-in), wakes on the Knob, the Talk button or incoming talk.
- **Provisioning:** see Platform: setup AP sets Wi-Fi, MQTT, admin password, Station name, Peer hostname and Pair key. Factory reset by holding the Talk button and the Knob's push at power-up.
- **Updates:** see Platform.
- **Pins (nanoESP32-C6, proposed 2026-12-10):**

  | GPIO | Use |
  |---|---|
  | 18, 19 | I2S BCLK, WS (mic and amp) |
  | 20 | I2S DOUT → MAX98357A DIN |
  | 21 | I2S DIN ← INMP441 SD |
  | 22 | Talk button (to GND) |
  | 2, 3 | Knob A, B (to GND, common pin) |
  | 10 | Knob push (to GND) |
  | 6, 7 | I2C0 SDA, SCL → OLED (board defaults) |
  | 23 | Light bar DIN (SPI2 MOSI, moved from GPIO7; SPI2 otherwise unused) |
  | 8 | on-board WS2812, unused (strapping pin) |
  | 0, 1, 11 | spare |

  Avoided: strapping 4, 5, 9, 15; JTAG 4–7 apart from I2C0 on 6/7 (JTAG goes over USB); USB 12, 13; UART0 16, 17; flash 24–30. One I2S peripheral, `I2S_DIR_BOTH`, 16 kHz, 2 × 32-bit slots, mic in the left slot.

## Risks and open facts

- [ ] **Zephyr I2S on ESP32-C6:** the in-tree driver supports RX + TX together (`I2S_DIR_BOTH`, shared BCLK/WS, 2 channels only; tested upstream on the C6). Hardware run pending: [spike](../../spikes/i2s-duplex/README.md).
- [x] **LEDs without I2S:** the C6 has one I2S, taken by audio, so WS2812 LEDs run through `worldsemi,ws2812-spi` on SPI2 (2026-12-09); used for the Light bar (2026-12-10).
- [ ] Light bar data level: WS2812B at 5 V wants ≥ 3.5 V high, the C6 gives 3.3 V. Usually works on a short wire; if it flickers, a 74AHCT1G125 level shifter.
- [ ] Board: same MuseLab nanoESP32-C6 as the zled boards, or another C6 board; check every pin above is on its headers.
- [ ] RAM: zled already uses ~240 KB of DRAM (data + bss + noinit, v0.15.0); audio adds I2S blocks (~25 KB), jitter buffer, crypto and the OLED framebuffer. Should fit in the C6's ~450 KB; measure on the first full build.
- [x] OLED: 0.96" SSD1306 I2C; Talk button: 30 mm arcade (owner, 2026-12-10).
- [ ] Encoder detents vs pulses (`gpio-qdec` steps-per-period) for the bought EC11.
- [ ] Wi-Fi coverage at both Stations' places (rooms TBD); RSSI and loss rate measured before mounting.
- [ ] ADPCM vs raw PCM: subjective listening test.
- [ ] Speaker choice confirmed by ear: loud and clear enough at room distance in the printed enclosure; back-chamber volume tuned.

## Tickets

| Issue | Title | Blocked by |
|---|---|---|
| [ISSUE-0001](../issues/ISSUE-0001-i2s-duplex-hardware-run.md) | I2S duplex spike on hardware | — |
| [ISSUE-0002](../issues/ISSUE-0002-firmware-skeleton-mcuboot-ci.md) | Firmware skeleton: MCUboot, SMP over UDP, CI release | — |
| [ISSUE-0003](../issues/ISSUE-0003-wifi-setup-ap-config-page.md) | Wi-Fi, setup AP, settings, configuration page | 0002 |
| [ISSUE-0004](../issues/ISSUE-0004-mqtt-ha-base.md) | MQTT and Home Assistant base | 0003 |
| [ISSUE-0005](../issues/ISSUE-0005-audio-path-local.md) | Audio path on one Station: codec, Chime, loopback | 0001, 0002 |
| [ISSUE-0006](../issues/ISSUE-0006-peer-audio-over-udp.md) | Talk between two Stations over UDP | 0003, 0005 |
| [ISSUE-0007](../issues/ISSUE-0007-pair-key-encryption.md) | Pair key: per-packet AEAD and replay protection | 0006 |
| [ISSUE-0008](../issues/ISSUE-0008-intercom-state-machine.md) | Intercom states: collision, busy, Do not disturb | 0006 |
| [ISSUE-0009](../issues/ISSUE-0009-knob-and-oled.md) | Knob and OLED | 0008 |
| [ISSUE-0010](../issues/ISSUE-0010-light-bar.md) | Light bar | 0004, 0008 |
| [ISSUE-0011](../issues/ISSUE-0011-ha-intercom-entities.md) | Home Assistant intercom entities | 0004, 0008 |
| [ISSUE-0012](../issues/ISSUE-0012-enclosure.md) | 3D-printed enclosure and assembly | 0005 |
| [ISSUE-0013](../issues/ISSUE-0013-two-station-acceptance-v0.1.0.md) | Acceptance on two Stations, release v0.1.0 | 0007, 0009–0012 |

No Station is mounted before ISSUE-0007 (plaintext audio only on the bench).

## Testing

- Loopback on one board: mic → encode → decode → speaker sounds clear.
- Two boards on the bench: latency measured (clap recorded on both ends) < 300 ms; 10 min of talk without dropouts at the Stations' RSSI.
- Wrong Pair key: no audio played, OLED and Light bar show key mismatch.
- Replayed packet capture (tcpdump + resend) is not played.
- Power cut and router restart: both Stations work again without hand steps.
- SMP update of one Station while the other is idle.

## Out of scope

- Full duplex, echo cancellation.
- More than two Stations, phone app.
- Audio through Home Assistant (no HA intercom, no remote listening).
- Doorbell or gate intercom (`home-network` expansion item 3 is a separate BCS device).
- Battery power.
- Placing the device on the market (own use only: no CRA duties).

## Possible later uses (not decided)

Owner, 2026-12-10: when a Station isn't in use as an intercom, it may do something else with the speaker. Each would be its own spec; v0.1.0 only keeps the door open.

- **Internet radio:** HTTP(S) streams, MP3 (and AAC if it fits), station list on the configuration page or from Home Assistant.
- **Bluetooth speaker:** a phone streaming to the Station. **Caveat:** the ESP32-C6 has Bluetooth LE only, no Classic, so no A2DP (what phones use). LE Audio needs ISO channels, which the C6's controller in Zephyr does not offer today. Likely not feasible on the C6; check again when picked up, or use a Wi-Fi path instead.
- **Wi-Fi audio receiver:** Snapcast client, DLNA/UPnP renderer or AirPlay; the realistic substitute for a BLE speaker.
- **Home Assistant media player / announcements:** TTS announcements, alarms, doorbell chime through the Stations.
- Other ideas as they come.

Constraints these uses put on the design now:

- **Intercom has priority:** an incoming talk (Chime + voice) interrupts any other playback, which resumes after.
- **Audio path not tied to 16 kHz:** the I2S setup is reconfigurable at runtime (music wants 44.1/48 kHz); the intercom keeps 16 kHz.
- **Resources:** C6 is one 160 MHz core, 512 KB SRAM, no PSRAM. MP3 decoding fits; TLS (HTTPS streams) plus a stream buffer is tight beside Wi-Fi and the intercom. Flash partitioning leaves room for a bigger image.
- **Speaker:** the 36–40 mm speaker is chosen for speech; music will sound thin.
- **PSRAM and flash (2026-12-10):** the ESP32-C6 has **no PSRAM interface** at all; a module with PSRAM means another chip. Intercom alone needs neither PSRAM nor more flash.
  - Flash: zled's signed image is ~1.0 MB; the intercom (audio, crypto, OLED fonts) is expected at ~1.2–1.5 MB, radio decoders and TLS add ~0.3–0.5 MB. The 8 MB board layout gives two 2.8 MB slots: **8 MB is enough with margin**; 16 MB only for stored sounds, fonts or assets.
  - RAM for radio: stream buffer 64–128 KB, TLS ~40–60 KB, decoder 30–60 KB, i.e. ~150–250 KB on top of zled's ~240 KB: doesn't fit the C6 beside Wi-Fi. **2 MB PSRAM is plenty; take 8 MB** where it costs the same. I2S DMA buffers stay in internal RAM (PSRAM is slower and not DMA-safe for that).
  - Chips with PSRAM in Zephyr (`ESP_SPIRAM`): **ESP32-S3** (2 × 240 MHz, mature support; e.g. N16R8 modules: 16 MB flash, 8 MB PSRAM), **ESP32-C5** (240 MHz RISC-V, dual-band Wi-Fi 6, newer), **ESP32-C61** (Wi-Fi 6, 2.4 GHz). None has Bluetooth Classic, so no A2DP either. `ESP_SPIRAM` defaults off with MCUboot: check it works with our MCUboot layout before choosing.
  - So: keep the firmware board-agnostic now (pins only in the board overlay, no C6-only APIs outside drivers), and pick an S3 N16R8 (or C5 with PSRAM) when the radio spec starts. A bigger speaker and back chamber would be part of that later spec.
