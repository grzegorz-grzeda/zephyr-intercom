# Glossary

**Station**:
One intercom unit: ESP32-C6 board, microphone, amplifier with speaker, Talk button, status LED, in its enclosure.
_Avoid_: Node (that is the `home-network` term for its network identity), device, terminal

**Peer**:
The other Station of the pair, as seen from one Station.

**Talk button**:
The push-to-talk button; audio is sent only while it is held.
_Avoid_: PTT key, call button

**Chime**:
The short tone a Station plays before received voice.

**Pair key**:
The 256-bit pre-shared key both Stations use to encrypt and authenticate audio packets.
_Avoid_: password, PSK (as a bare term; Wi-Fi also has one)
