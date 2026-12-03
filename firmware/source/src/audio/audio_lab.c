/* Isolated output-only audio diagnostic for Waveshare RP2350-Touch-LCD-3.5.
 * Original minimal register driver based on the ES8311 manufacturer register
 * guide; fixed board pin/clock facts cross-checked against Waveshare demo.
 * No ESPRESSIF-licensed codec driver copied. See AUDIO-NOTES.txt for sources.
 * Used only once during verified normal startup, before wallet interaction. */
#include "audio_lab.h"

#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "hardware/i2c.h"
#include "hardware/pio.h"
#include "hardware/resets.h"
#include "pico/stdlib.h"
#include "audio_lab.pio.h"

#include <stdint.h>

enum {
    CODEC_ADDR = 0x18, PIN_DOUT = 12, PIN_MCLK = 14,
    PIN_LRCK = 15, PIN_BCLK = 16, PIN_PA = 17,
    SAMPLE_HZ = 24000, MCLK_HZ = 6144000,
    TONE_SAMPLES = 2400, PA_SETTLE_SAMPLES = 4800, TONE_GAIN = 4,
};

static PIO const audio_pio = pio1;
static int sm_mclk = -1, sm_dout = -1;
static int offset_mclk, offset_dout;
static bool have_mclk_program, have_dout_program, codec_seen, active;

static bool reg_write(uint8_t reg, uint8_t val) {
    uint8_t data[2] = {reg, val};
    return i2c_write_timeout_us(i2c1, CODEC_ADDR, data, 2, false, 10000) == 2;
}

static bool reg_read(uint8_t reg, uint8_t *val) {
    return i2c_write_timeout_us(i2c1, CODEC_ADDR, &reg, 1, true, 10000) == 1 &&
           i2c_read_timeout_us(i2c1, CODEC_ADDR, val, 1, false, 10000) == 1;
}

static bool checked_write(uint8_t reg, uint8_t val) {
    uint8_t readback;
    return reg_write(reg, val) && reg_read(reg, &readback) && readback == val;
}

static bool init_pio(void) {
    sm_mclk = pio_claim_unused_sm(audio_pio, false);
    if (sm_mclk < 0) return false;
    sm_dout = pio_claim_unused_sm(audio_pio, false);
    if (sm_dout < 0) return false;
    offset_mclk = pio_add_program(audio_pio, &audio_lab_mclk_program);
    if (offset_mclk < 0) return false;
    have_mclk_program = true;
    /* The second program must fit with MCLK already occupying PIO memory. */
    offset_dout = pio_add_program(audio_pio, &audio_lab_dout_program);
    if (offset_dout < 0) return false;
    have_dout_program = true;

    pio_sm_config mc = audio_lab_mclk_program_get_default_config(offset_mclk);
    sm_config_set_set_pins(&mc, PIN_MCLK, 1);
    if (pio_sm_init(audio_pio, (uint)sm_mclk, offset_mclk, &mc) != PICO_OK)
        return false;
    pio_gpio_init(audio_pio, PIN_MCLK);
    pio_sm_set_pindirs_with_mask(audio_pio, (uint)sm_mclk,
                                  1u << PIN_MCLK, 1u << PIN_MCLK);
    /* SET is mapped to the single MCLK pin in mc above. */
    pio_sm_exec(audio_pio, (uint)sm_mclk, pio_encode_set(pio_pins, 0));
    /* Five PIO instructions per MCLK cycle; divider is a 16.8 register. */
    enum { divider_unit_hz = 5u * MCLK_HZ / 256u };
    _Static_assert((5u * MCLK_HZ) % 256u == 0, "inexact divider unit");
    uint32_t clock_hz = clock_get_hz(clk_sys);
    uint32_t divider = (clock_hz + divider_unit_hz / 2u) / divider_unit_hz;
    if (divider < 256u || divider > 0xffffffu) return false;
    pio_sm_set_clkdiv_int_frac8(audio_pio, (uint)sm_mclk,
                                (uint16_t)(divider >> 8), (uint8_t)divider);

    pio_sm_config dc = audio_lab_dout_program_get_default_config(offset_dout);
    sm_config_set_out_pins(&dc, PIN_DOUT, 1);
    sm_config_set_out_shift(&dc, false, false, 32);
    if (pio_sm_init(audio_pio, (uint)sm_dout, offset_dout, &dc) != PICO_OK)
        return false;
    pio_gpio_init(audio_pio, PIN_DOUT);
    pio_sm_set_pindirs_with_mask(audio_pio, (uint)sm_dout,
                                  1u << PIN_DOUT, 1u << PIN_DOUT);
    gpio_init(PIN_LRCK);
    gpio_init(PIN_BCLK);
    gpio_set_dir(PIN_LRCK, GPIO_IN);
    gpio_set_dir(PIN_BCLK, GPIO_IN);
    pio_sm_set_enabled(audio_pio, (uint)sm_mclk, true);
    pio_sm_set_enabled(audio_pio, (uint)sm_dout, true);
    return true;
}

static bool codec_configure(void) {
    uint8_t id1, id2;
    if (!reg_read(0xfd, &id1) || !reg_read(0xfe, &id2) ||
        id1 != 0x83 || id2 != 0x11) return false;
    codec_seen = true;
    /* Master I2S, external 6.144 MHz MCLK, 24 kHz, 16-bit slots. ADC stays off. */
    if (!reg_write(0x00, 0x1f)) return false;
    sleep_ms(20);
    if (!reg_write(0x00, 0x00) || !reg_write(0x00, 0xc2)) return false;
    const uint8_t config[][2] = {
        {0x01, 0x35}, {0x02, 0x00}, {0x03, 0x10}, {0x04, 0x10},
        {0x05, 0x00}, {0x06, 0x07}, {0x07, 0x10}, {0x08, 0xff},
        {0x09, 0x0c}, {0x0d, 0x31}, {0x0e, 0x7a}, {0x12, 0x00},
        {0x13, 0x10}, {0x37, 0x08}, {0x32, 0xbf}, {0x31, 0x60},
    };
    for (unsigned i = 0; i < sizeof config / sizeof config[0]; ++i) {
        if (!checked_write(config[i][0], config[i][1])) return false;
    }
    return true;
}

static bool put_sample(int16_t sample, absolute_time_t deadline,
                       void (*heartbeat)(void)) {
    uint32_t packed = ((uint32_t)(uint16_t)sample << 16) | (uint16_t)sample;
    while (pio_sm_is_tx_fifo_full(audio_pio, (uint)sm_dout)) {
        if (time_reached(deadline)) return false;
        if (heartbeat) heartbeat();
        tight_loop_contents();
    }
    pio_sm_put(audio_pio, (uint)sm_dout, packed);
    return !time_reached(deadline);
}

static bool tone(unsigned hz, unsigned count, absolute_time_t deadline,
                 void (*heartbeat)(void)) {
    uint32_t phase = 0;
    const uint32_t step = (uint32_t)(((uint64_t)hz << 32) / SAMPLE_HZ);
    for (unsigned i = 0; i < count; ++i) {
        phase += step;
        /* Triangle peaks at 1024/32768 (-30 dBFS) before the edge ramps. */
        uint32_t p = phase >> 22;
        int16_t sample = hz == 0 ? 0 :
            (int16_t)(TONE_GAIN * (p < 512 ? (int)p - 256 : 768 - (int)p));
        if (hz && i < 240u) sample = (int16_t)(sample * (int)i / 240);
        if (hz && i + 240u >= count)
            sample = (int16_t)(sample * (int)(count - i - 1u) / 240);
        if (!put_sample(sample, deadline, heartbeat)) return false;
        if (heartbeat && (i & 127u) == 0) heartbeat();
    }
    return true;
}

void audio_lab_stop(void) {
    gpio_put(PIN_PA, 0);
    gpio_init(PIN_PA);
    gpio_put(PIN_PA, 0);
    gpio_set_dir(PIN_PA, GPIO_OUT);
    if (codec_seen) {
        (void)reg_write(0x31, 0x60); /* DAC mute */
        (void)reg_write(0x32, 0x00); /* volume zero */
    }
    if (sm_dout >= 0) {
        pio_sm_set_enabled(audio_pio, (uint)sm_dout, false);
        pio_sm_clear_fifos(audio_pio, (uint)sm_dout);
        pio_sm_unclaim(audio_pio, (uint)sm_dout);
        sm_dout = -1;
    }
    if (sm_mclk >= 0) {
        pio_sm_set_enabled(audio_pio, (uint)sm_mclk, false);
        pio_sm_unclaim(audio_pio, (uint)sm_mclk);
        sm_mclk = -1;
    }
    if (have_dout_program) {
        pio_remove_program(audio_pio, &audio_lab_dout_program, offset_dout);
        have_dout_program = false;
    }
    if (have_mclk_program) {
        pio_remove_program(audio_pio, &audio_lab_mclk_program, offset_mclk);
        have_mclk_program = false;
    }
    gpio_init(PIN_DOUT);
    gpio_init(PIN_MCLK);
    gpio_set_dir(PIN_DOUT, GPIO_IN);
    gpio_set_dir(PIN_MCLK, GPIO_IN);
    codec_seen = false;
    active = false;
}

void audio_lab_emergency_off(void) {
    /* Fault context: deassert the amplifier without I2C, PIO or waits. */
    gpio_put(PIN_PA, 0);
    reset_block_mask(RESETS_RESET_PIO1_BITS);
}

void audio_startup_chime(void) {
    /* The caller checked the complete security boundary. Only this Secure
     * peripheral leaves reset briefly. USB, DMA and core1 remain stopped. */
    unreset_block_mask(RESETS_RESET_PIO1_BITS);
    absolute_time_t deadline=make_timeout_time_ms(5);
    while (!(resets_hw->reset_done & RESETS_RESET_PIO1_BITS)) {
        if (time_reached(deadline)) goto restore;
    }
    (void)audio_lab_play(NULL);
restore:
    audio_lab_emergency_off();
    /* Caller checks the full boundary again before opening the vault. */
}

bool audio_lab_play(void (*heartbeat)(void)) {
    if (active) return false;
    active = true;
    gpio_put(PIN_PA, 0);
    gpio_init(PIN_PA);
    gpio_put(PIN_PA, 0);
    gpio_set_dir(PIN_PA, GPIO_OUT);
    bool ok = init_pio() && codec_configure();
    if (ok) {
        /* Feed silent frames before enabling the analog amplifier. */
        absolute_time_t deadline = make_timeout_time_ms(1500);
        for (unsigned i = 0; ok && i < 256; ++i)
            ok = put_sample(0, deadline, heartbeat);
        if (ok) ok = checked_write(0x31, 0x00);
        if (ok) gpio_put(PIN_PA, 1);
        /* NS4150B startup is typically 120 ms; send 200 ms silence first. */
        if (ok) ok = tone(0, PA_SETTLE_SAMPLES, deadline, heartbeat) &&
                     tone(660, TONE_SAMPLES, deadline, heartbeat) &&
                     tone(880, TONE_SAMPLES, deadline, heartbeat);
        for (unsigned i = 0; ok && i < 256; ++i)
            ok = put_sample(0, deadline, heartbeat);
        if (ok) {
            absolute_time_t drain = make_timeout_time_ms(20);
            while (!pio_sm_is_tx_fifo_empty(audio_pio, (uint)sm_dout) &&
                   !time_reached(drain)) tight_loop_contents();
            ok = pio_sm_is_tx_fifo_empty(audio_pio, (uint)sm_dout);
        }
    }
    audio_lab_stop();
    return ok;
}
