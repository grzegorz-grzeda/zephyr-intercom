# Glossary

**Station**:
One intercom unit: ESP32-C6 board, microphone, amplifier with speaker, Talk button, status LED, in its enclosure.
_Avoid_: Node (that is the `home-network` term for its network identity), device, terminal

**Peer**:
The other Station of the pair, as seen from one Station.

**Talk button**:
The push-to-talk button; audio is sent only while it is held.
_Avoid_: PTT key, call button

**Knob**:
The rotary encoder with a push switch: turn for volume, press for Do not disturb, hold for the menu.
_Avoid_: encoder (in user-facing text), dial

**Do not disturb**:
A Station state in which incoming talk is not played and the Peer is told so.
_Avoid_: mute (that is volume zero)

**Light bar**:
The 8-LED WS2812B stick on a Station's front: shows talk, volume and errors at a glance.
_Avoid_: status LED (that was the board's LED), strip

**Chime**:
The short tone a Station plays before received voice.

**Pair key**:
The 256-bit pre-shared key both Stations use to encrypt and authenticate audio packets.
_Avoid_: password, PSK (as a bare term; Wi-Fi also has one)
