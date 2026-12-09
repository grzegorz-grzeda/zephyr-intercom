/*
 * I2S duplex spike: INMP441 in, MAX98357A out, one ESP32-C6 I2S peripheral.
 *
 * Answers SPEC-0001's first open fact: can Zephyr's ESP32 I2S driver run RX
 * and TX together (shared BCLK/WS, DMA) at 16 kHz, continuously, without
 * underruns?
 *
 * Behaviour:
 *   - at start: a 300 ms 1 kHz tone (the Chime prototype)
 *   - Talk button held: microphone looped back to the speaker (keep the mic
 *     away from the speaker or it howls)
 *   - else: silence
 *   - every second: blocks, errors, elapsed ms, mic peak/RMS (16-bit scale)
 *
 * Format: 16 kHz, 2 slots x 32 bit (the driver only does 2 channels). The
 * INMP441 (L/R to GND) sends 24-bit data MSB-aligned in the left slot.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/i2s.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/util.h>

#define SAMPLE_RATE     16000
#define CHANNELS        2
#define BYTES_PER_SLOT  4
#define FRAME_MS        20
#define FRAMES_PER_BLK  (SAMPLE_RATE * FRAME_MS / 1000) /* 320 */
#define BLOCK_SIZE      (FRAMES_PER_BLK * CHANNELS * BYTES_PER_SLOT)
#define BLOCK_COUNT     (CONFIG_I2S_ESP32_RX_BLOCK_COUNT + CONFIG_I2S_ESP32_TX_BLOCK_COUNT + 2)
#define PREFILL_BLOCKS  2
#define STATS_BLOCKS    (1000 / FRAME_MS)

#define CHIME_HZ        1000
#define CHIME_BLOCKS    (300 / FRAME_MS)
#define CHIME_AMPLITUDE 8000 /* 16-bit scale, about -12 dBFS */

#define LOOPBACK_SHIFT  14 /* 32-bit slot -> 16-bit sample with +6 dB gain */

K_MEM_SLAB_DEFINE_STATIC(audio_slab, BLOCK_SIZE, BLOCK_COUNT, 4);

static const struct device *const i2s_dev = DEVICE_DT_GET(DT_ALIAS(i2s_audio));
static const struct gpio_dt_spec talk = GPIO_DT_SPEC_GET(DT_ALIAS(talk_button), gpios);

/* Quarter of a 1 kHz sine at 16 kHz is 4 samples: one period = 16 samples. */
static const int16_t sine16[16] = {
	0, 3062, 5657, 7391, 8000, 7391, 5657, 3062,
	0, -3062, -5657, -7391, -8000, -7391, -5657, -3062,
};

BUILD_ASSERT(SAMPLE_RATE / CHIME_HZ == ARRAY_SIZE(sine16), "sine table must be one period");
BUILD_ASSERT(CHIME_AMPLITUDE == 8000, "sine table is scaled for 8000");

struct stats {
	uint32_t blocks;
	uint32_t errors;
	int32_t peak;
	uint64_t sum_sq;
	int64_t sum;
	uint32_t samples;
};

static int16_t clip16(int32_t v)
{
	return (int16_t)CLAMP(v, INT16_MIN, INT16_MAX);
}

static uint32_t isqrt64(uint64_t v)
{
	uint64_t r = 0;
	uint64_t bit = 1ULL << 62;

	while (bit > v) {
		bit >>= 2;
	}
	while (bit != 0) {
		if (v >= r + bit) {
			v -= r + bit;
			r = (r >> 1) + bit;
		} else {
			r >>= 1;
		}
		bit >>= 2;
	}
	return (uint32_t)r;
}

static void process_block(int32_t *buf, bool talking, uint32_t *chime_left, struct stats *st)
{
	static int32_t dc; /* one-pole high-pass state, 8 fractional bits */

	for (int i = 0; i < FRAMES_PER_BLK; i++) {
		int32_t mic = buf[2 * i] >> 16; /* left slot, 16-bit scale for stats */
		int32_t out;

		st->sum += mic;
		st->sum_sq += (int64_t)mic * mic;
		st->peak = MAX(st->peak, mic < 0 ? -mic : mic);
		st->samples++;

		if (*chime_left > 0) {
			out = sine16[i % ARRAY_SIZE(sine16)];
		} else if (talking) {
			int32_t s = buf[2 * i] >> LOOPBACK_SHIFT;

			dc += ((s << 8) - dc) >> 10; /* removes the INMP441's DC offset */
			out = clip16(s - (dc >> 8));
		} else {
			out = 0;
		}

		buf[2 * i] = out << 16;
		buf[2 * i + 1] = out << 16;
	}

	if (*chime_left > 0) {
		(*chime_left)--;
	}
}

static int start_streams(void)
{
	struct i2s_config cfg = {
		.word_size = 32,
		.channels = CHANNELS,
		.format = I2S_FMT_DATA_FORMAT_I2S,
		.options = I2S_OPT_BIT_CLK_CONTROLLER | I2S_OPT_FRAME_CLK_CONTROLLER,
		.frame_clk_freq = SAMPLE_RATE,
		.mem_slab = &audio_slab,
		.block_size = BLOCK_SIZE,
		.timeout = 1000,
	};
	int ret = i2s_configure(i2s_dev, I2S_DIR_BOTH, &cfg);

	if (ret < 0) {
		printk("i2s_configure(BOTH) failed: %d\n", ret);
		return ret;
	}

	for (int i = 0; i < PREFILL_BLOCKS; i++) {
		void *blk;

		ret = k_mem_slab_alloc(&audio_slab, &blk, K_NO_WAIT);
		if (ret < 0) {
			return ret;
		}
		memset(blk, 0, BLOCK_SIZE);
		ret = i2s_write(i2s_dev, blk, BLOCK_SIZE);
		if (ret < 0) {
			printk("prefill write failed: %d\n", ret);
			return ret;
		}
	}

	ret = i2s_trigger(i2s_dev, I2S_DIR_BOTH, I2S_TRIGGER_START);
	if (ret < 0) {
		printk("trigger START(BOTH) failed: %d\n", ret);
	}
	return ret;
}

int main(void)
{
	struct stats st = {0};
	uint32_t chime_left = CHIME_BLOCKS;
	int64_t t0;

	printk("i2s-duplex spike: %d Hz, %d x %d bit, %d ms blocks (%d B)\n", SAMPLE_RATE,
	       CHANNELS, BYTES_PER_SLOT * 8, FRAME_MS, BLOCK_SIZE);

	if (!device_is_ready(i2s_dev) || !gpio_is_ready_dt(&talk)) {
		printk("devices not ready\n");
		return 0;
	}
	gpio_pin_configure_dt(&talk, GPIO_INPUT);

	while (true) {
		if (start_streams() < 0) {
			k_sleep(K_SECONDS(1));
			i2s_trigger(i2s_dev, I2S_DIR_BOTH, I2S_TRIGGER_DROP);
			continue;
		}
		t0 = k_uptime_get();

		while (true) {
			void *blk;
			size_t size;
			int ret = i2s_read(i2s_dev, &blk, &size);

			if (ret < 0) {
				printk("i2s_read: %d, restarting\n", ret);
				st.errors++;
				break;
			}

			process_block(blk, gpio_pin_get_dt(&talk) == 1, &chime_left, &st);

			ret = i2s_write(i2s_dev, blk, size);
			if (ret < 0) {
				printk("i2s_write: %d, restarting\n", ret);
				k_mem_slab_free(&audio_slab, blk);
				st.errors++;
				break;
			}

			if (++st.blocks % STATS_BLOCKS == 0) {
				int64_t now = k_uptime_get();
				int32_t mean = (int32_t)(st.sum / st.samples);
				uint64_t var = st.sum_sq / st.samples - (int64_t)mean * mean;

				printk("blocks %u err %u %lld ms | mic peak %d rms %u dc %d | talk %d\n",
				       st.blocks, st.errors, now - t0, st.peak, isqrt64(var), mean,
				       gpio_pin_get_dt(&talk));
				t0 = now;
				st.peak = 0;
				st.sum = 0;
				st.sum_sq = 0;
				st.samples = 0;
			}
		}

		i2s_trigger(i2s_dev, I2S_DIR_BOTH, I2S_TRIGGER_DROP);
	}
	return 0;
}
