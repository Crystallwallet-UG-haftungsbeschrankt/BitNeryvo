/* Copyright (c) 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS. */
#include "bw_sd_media_backend.h"
#include "hardware/spi.h"
#include "hardware/resets.h"
#include "pico/stdlib.h"

enum { SD_SCK=26, SD_MOSI=27, SD_MISO=28, SD_CS=31 };
static bool spi_failed;
static bool spi_open, card_ready;
static uint64_t card_sectors;
static bool delay_ms(unsigned ms) {
    /* The supervisor masks interrupts: SDK sleep_ms may wait on alarm IRQs.
     * Use timer polling with a second finite bound for a stopped timer. */
    uint32_t start=time_us_32();
    for (unsigned polls=0; polls<1048576u; ++polls)
        if ((uint32_t)(time_us_32()-start)>=ms*1000u) return true;
    return false;
}
static bool initialize_spi(void) {
    /* SDK spi_init waits forever for RESET_DONE and enables DMA DREQ. This
     * owner uses polling only, with a bounded reset handshake instead. */
    reset_block_num(SPI_RESET_NUM(spi1));
    unreset_block_num(SPI_RESET_NUM(spi1));
    uint32_t start=time_us_32();
    for (unsigned polls=0; polls<16384; ++polls) {
        if (resets_hw->reset_done & (1u << SPI_RESET_NUM(spi1))) {
            spi_set_baudrate(spi1,250000);
            spi_set_format(spi1,8,SPI_CPOL_0,SPI_CPHA_0,SPI_MSB_FIRST);
            spi_get_hw(spi1)->dmacr=0;
            spi_get_hw(spi1)->cr1=SPI_SSPCR1_SSE_BITS;
            return true;
        }
        if ((uint32_t)(time_us_32()-start)>=1000u) break;
    }
    reset_block_num(SPI_RESET_NUM(spi1));
    return false;
}
static uint8_t exchange(uint8_t value) {
    if (spi_failed) return 0xff;
    /* One transfer outstanding. Bound a stalled controller as well as a card
     * that never returns a data token. The slowest configured byte is 32 us. */
    uint32_t start = time_us_32();
    for (unsigned polls=0; polls<16384; ++polls) {
        if (spi_is_writable(spi1)) {
            spi_get_hw(spi1)->dr = value;
            for (unsigned rx=0; rx<16384; ++rx) {
                if (spi_is_readable(spi1)) return (uint8_t)spi_get_hw(spi1)->dr;
                if ((uint32_t)(time_us_32()-start)>=1000u) break;
            }
            break;
        }
        if ((uint32_t)(time_us_32()-start)>=1000u) break;
    }
    spi_failed = true;
    return 0xff;
}
uint32_t bw_sd_milliseconds(void) { return to_ms_since_boot(get_absolute_time()); }
static void release_card(void) {
    gpio_put(SD_CS, 1);
    exchange(0xff);
}
static uint8_t command_crc(uint8_t number, uint32_t arg) {
    uint8_t bytes[5] = { (uint8_t)(0x40u|number), (uint8_t)(arg>>24),
        (uint8_t)(arg>>16), (uint8_t)(arg>>8), (uint8_t)arg };
    uint8_t crc=0;
    for (unsigned i=0; i<5; ++i) {
        uint8_t value=bytes[i];
        for (unsigned bit=0; bit<8; ++bit) {
            bool mix=((crc&0x40u)!=0u)!=((value&0x80u)!=0u);
            crc=(uint8_t)((crc<<1)&0x7fu);
            if (mix) crc^=0x09u;
            value<<=1;
        }
    }
    return (uint8_t)((crc<<1)|1u);
}
/* Transfer one SPI command. Leave CS asserted for an optional response body. */
static uint8_t command(uint8_t number, uint32_t arg) {
    release_card();
    gpio_put(SD_CS, 0);
    uint32_t start = bw_sd_milliseconds();
    bool idle=false;
    for (unsigned polls=0; polls<32768; ++polls) {
        if (exchange(0xff)==0xff) { idle=true; break; }
        if (spi_failed || (uint32_t)(bw_sd_milliseconds()-start) >= 100) break;
    }
    if (!idle) return 0xff;
    exchange(0x40u | number);
    for (int shift=24; shift>=0; shift-=8) exchange((uint8_t)(arg>>shift));
    exchange(command_crc(number,arg));
    for (unsigned i=0; i<16; ++i) {
        uint8_t r=exchange(0xff);
        if (!(r & 0x80)) return r;
    }
    return 0xff;
}
static uint32_t response_word(void) {
    uint32_t v=0;
    for (unsigned i=0; i<4; ++i) v=(v<<8)|exchange(0xff);
    return v;
}
static bool data_block(uint8_t *dst, size_t length) {
    uint32_t start=bw_sd_milliseconds();
    uint8_t token=0xff;
    for (unsigned polls=0; polls<65536; ++polls) {
        token=exchange(0xff);
        if (token==0xfe) break;
        if (spi_failed || token!=0xff || (uint32_t)(bw_sd_milliseconds()-start)>=200) return false;
    }
    if (token!=0xfe) return false;
    uint16_t crc=0;
    for (size_t i=0; i<length; ++i) {
        dst[i]=exchange(0xff);
        if (spi_failed) return false;
        crc ^= (uint16_t)dst[i]<<8;
        for (unsigned bit=0; bit<8; ++bit)
            crc=(uint16_t)((crc<<1)^((crc & 0x8000u) ? 0x1021u : 0u));
    }
    uint16_t wire=(uint16_t)exchange(0xff)<<8;
    wire|=exchange(0xff);
    return !spi_failed && crc==wire;
}
void bw_sd_media_init_idle(void) {
    gpio_pull_up(SD_CS);
    gpio_init(SD_CS);
    gpio_put(SD_CS,1);
    gpio_set_dir(SD_CS,GPIO_OUT);
}
void bw_sd_media_close(void) {
    card_ready=false;
    card_sectors=0;
    if (!spi_open) return;
    release_card();
    spi_deinit(spi1);
    gpio_deinit(SD_MISO); gpio_deinit(SD_MOSI); gpio_deinit(SD_SCK);
    spi_open=false;
    /* Stay deselected between transfers. */
}
bool bw_sd_media_open(uint64_t *sectors) {
    uint8_t csd[16];
    bw_sd_media_close();
    if (!sectors) return false;
    *sectors=0;
    spi_failed=false;
    bw_sd_media_init_idle();
    if (!initialize_spi()) return false;
    spi_open=true;
    gpio_set_function(SD_SCK,GPIO_FUNC_SPI);
    gpio_set_function(SD_MOSI,GPIO_FUNC_SPI);
    gpio_set_function(SD_MISO,GPIO_FUNC_SPI); gpio_pull_up(SD_MISO);
    if (!delay_ms(2)) goto fail;
    for (unsigned i=0; i<10; ++i) exchange(0xff);
    if (command(0,0)!=1 || command(8,0x1aa)!=1 || response_word()!=0x1aa) goto fail;
    uint32_t start=bw_sd_milliseconds();
    bool initialized=false;
    for (unsigned polls=0; polls<2048; ++polls) {
        if (command(55,0)!=1) goto fail;
        uint8_t r=command(41,0x40000000);
        if (!r) { initialized=true; break; }
        if (r!=1 || (uint32_t)(bw_sd_milliseconds()-start)>=1500) goto fail;
        if (!delay_ms(1)) goto fail;
    }
    if (!initialized) goto fail;
    if (command(58,0)!=0) goto fail;
    uint32_t ocr=response_word();
    if ((ocr&0xc0000000u)!=0xc0000000u || !(ocr&0x00ff8000u)) goto fail;
    if (command(9,0)!=0 || !data_block(csd,sizeof csd) || (csd[0]>>6)!=1) goto fail;
    uint32_t size=((uint32_t)(csd[7]&0x3f)<<16)|((uint32_t)csd[8]<<8)|csd[9];
    *sectors=((uint64_t)size+1)*1024;
    if (*sectors>UINT32_MAX) goto fail;
    /* Require CRC checking for both reads and writes. */
    if (command(59,1)!=0) goto fail;
    release_card();
    if (spi_failed) { *sectors=0; goto fail; }
    spi_set_baudrate(spi1, 4000000);
    card_sectors=*sectors;
    card_ready=true;
    return true;
fail:
    bw_sd_media_close(); return false;
}
bool bw_sd_media_read(uint32_t lba, uint8_t dst[512]) {
    if (!card_ready || !dst || (uint64_t)lba>=card_sectors) return false;
    bool ok=command(17,lba)==0 && data_block(dst,512);
    release_card();
    if (!ok || spi_failed) { bw_sd_media_close(); return false; }
    return true;
}
bool bw_sd_media_write(uint32_t lba, const uint8_t src[512]) {
    if (!card_ready || !src || (uint64_t)lba>=card_sectors) return false;
    bool ok=command(24,lba)==0;
    if (ok) {
        exchange(0xff);
        exchange(0xfe);
        uint16_t crc=0;
        for (unsigned i=0; i<512 && !spi_failed; ++i) {
            uint8_t value=src[i];
            exchange(value);
            crc^=(uint16_t)value<<8;
            for (unsigned bit=0; bit<8; ++bit)
                crc=(uint16_t)((crc<<1)^((crc&0x8000u)?0x1021u:0u));
        }
        exchange((uint8_t)(crc>>8));
        exchange((uint8_t)crc);
        uint8_t response=exchange(0xff);
        ok=!spi_failed && (response&0x1fu)==0x05u;
        if (ok) {
            uint32_t start=bw_sd_milliseconds();
            bool ready=false;
            for (unsigned polls=0; polls<262144; ++polls) {
                uint8_t busy=exchange(0xff);
                if (spi_failed) { ok=false; break; }
                if (busy==0xff) { ready=true; break; }
                if ((uint32_t)(bw_sd_milliseconds()-start)>=500u) { ok=false; break; }
            }
            if (!ready) ok=false;
            if (ok) {
                ok=command(13,0)==0 && exchange(0xff)==0;
            }
        }
    }
    release_card();
    if (!ok || spi_failed) { bw_sd_media_close(); return false; }
    return true;
}
