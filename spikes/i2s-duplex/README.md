# Spike: I2S duplex on ESP32-C6 (Zephyr)

Answers SPEC-0001's first open fact: can Zephyr's ESP32 I2S driver run the INMP441 (RX) and the MAX98357A (TX) together on the C6's single I2S peripheral?

## Findings (2026-12-09, code reading + build)

Zephyr `v4.5.0-1406-gdecee24b4fb` (`~/zephyrproject`, same as zephyr-ha-led), `drivers/i2s/i2s_esp32.c`:

- **`I2S_DIR_BOTH` is supported.** RX becomes clock target and shares TX's BCLK/WS (`i2s_ll_share_bck_ws`). Upstream runs the I2S API test on `esp32c6_devkitc/hpcore` with `CONFIG_I2S_TEST_USE_I2S_DIR_BOTH=y`, so the path is exercised on this SoC.
- **Only 2 channels.** Mono is not accepted: run stereo, 32-bit slots, mic in the left slot (INMP441 L/R to GND), the same sample in both TX slots.
- **One config for both directions** (same rate and word size): 16 kHz, 32-bit, I2S format. BCLK 1.024 MHz, fine for both parts.
- **The C6 has one I2S.** zephyr-ha-led drives its WS2812 through I2S, so the intercom can't: the board's WS2812 status LED (GPIO8) goes through `worldsemi,ws2812-spi` on SPI2 instead.
- No loopback or ping-pong options (not needed).

The spike builds cleanly for `esp32c6_devkitc/esp32c6/hpcore` (no warnings, ~139 kB flash).

**Not yet verified on hardware:** that it runs continuously without underruns, and how it sounds. That needs a free board with the INMP441 and MAX98357A wired as below.

## Wiring

| ESP32-C6 | INMP441 | MAX98357A |
|---|---|---|
| GPIO18 (BCLK) | SCK | BCLK |
| GPIO19 (WS) | WS | LRC |
| GPIO20 (DOUT) | — | DIN |
| GPIO21 (DIN) | SD | — |
| 3V3 | VDD | — |
| 5V | — | VIN |
| GND | GND, L/R | GND |
| GPIO22 | Talk button to GND | — |

MAX98357A SD and GAIN left open: (L+R)/2 output, 9 dB gain. Talk button: any momentary button between GPIO22 and GND (internal pull-up).

## Build and flash

```bash
source ~/zephyrproject/.venv/bin/activate
cd ~/zephyrproject
west build -p always -b esp32c6_devkitc/esp32c6/hpcore -d build-i2s ~/projects/zephyr-intercom/spikes/i2s-duplex
west flash -d build-i2s
west espressif monitor -d build-i2s
```

Flash a **spare** board, not one already in use (check which `/dev/ttyACM*` it is).

## Pass criteria

1. A 300 ms 1 kHz tone at start (TX works).
2. The stats line every second shows `err 0` and about `1000 ms` per line for at least 10 minutes (no underruns, the clock is right).
3. Mic peak/RMS rise when speaking or clapping and fall back when quiet; `dc` is stable (RX works, data aligned).
4. Holding the Talk button: your voice from the speaker, no crackle (RX and TX together). Keep the mic away from the speaker, or it howls.
