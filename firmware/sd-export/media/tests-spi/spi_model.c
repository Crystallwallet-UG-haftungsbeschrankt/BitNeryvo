/* Host-only SDK/SPI model for the actual RP2350 SD reader. */
#include "bw_sd_media_backend.h"
#include "hardware/spi.h"
#include "hardware/resets.h"
#include "pico/stdlib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static spi_inst_t instance;
spi_inst_t *spi1=&instance;
static spi_hw_t hw;
static resets_hw_t reset_hw;
resets_hw_t *resets_hw=&reset_hw;
static uint64_t micros;
static bool selected;
static bool cs_output, cs_pull_up, cs_high, idle_setup;
static unsigned sd_bus_events;
static unsigned command_bytes, cmd_count[64], write_commands, init_baud, fast_baud;
static uint8_t command_packet[6], response[600];
static size_t response_size, response_pos;
static bool awaiting_write_token;
static bool busy_forever;
static unsigned write_remaining;
static uint8_t written[514];
static const char *scenario;
static bool is(const char *name) { return strcmp(scenario,name)==0; }

uint32_t time_us_32(void) { if(!is("stall-timer"))micros+=50; return (uint32_t)micros; }
absolute_time_t get_absolute_time(void) { micros+=1000; return micros; }
uint32_t to_ms_since_boot(absolute_time_t t) { return (uint32_t)(t/1000); }
void sleep_ms(uint32_t n) { micros+=(uint64_t)n*1000; }
void gpio_init(unsigned pin) {
    if(pin==31) {cs_output=false;cs_high=false;}
    else if(idle_setup)abort();
}
void gpio_put(unsigned pin,int value) {
    if(pin==31) {
        cs_high=value!=0;
        selected=cs_output && !cs_high;
        if(idle_setup && selected)abort();
        if(!selected) { response_size=response_pos=0; command_bytes=0; }
    }
}
void gpio_set_dir(unsigned pin,int dir) {
    if(pin==31) {
        cs_output=dir==GPIO_OUT;
        selected=cs_output && !cs_high;
        if(selected && idle_setup)abort();
    }
}
void gpio_set_function(unsigned pin,int f) { (void)pin;(void)f;++sd_bus_events; }
void gpio_pull_up(unsigned pin) { if(pin==31)cs_pull_up=true; }
void gpio_deinit(unsigned pin) { (void)pin; }
spi_hw_t *spi_get_hw(spi_inst_t *s) { (void)s;return &hw; }
bool spi_is_writable(spi_inst_t *s) { (void)s;return !is("stall-write"); }
uint32_t spi_init(spi_inst_t *s,uint32_t baud) { (void)s;init_baud=baud;return baud; }
void spi_deinit(spi_inst_t *s) { (void)s; }
uint32_t spi_set_baudrate(spi_inst_t *s,uint32_t baud) {
    (void)s;if(!init_baud)init_baud=baud;else fast_baud=baud;return baud;
}
void spi_set_format(spi_inst_t *s,unsigned n,int cpol,int cpha,int order) {
    (void)s;if(n!=8 || cpol || cpha || order)abort();
}
void reset_block_num(unsigned n) { ++sd_bus_events;reset_hw.reset_done &= ~(1u<<n); }
void unreset_block_num(unsigned n) { if(!is("stall-reset"))reset_hw.reset_done|=1u<<n; }

static void push(uint8_t b) { if(response_size>=sizeof response) abort();response[response_size++]=b; }
static uint16_t crc16(const uint8_t *p,size_t n) {
    uint16_t crc=0;
    for(size_t i=0;i<n;++i) {
        crc^=(uint16_t)p[i]<<8;
        for(unsigned bit=0;bit<8;++bit)
            crc=(uint16_t)((crc<<1)^((crc&0x8000u)?0x1021u:0u));
    }
    return crc;
}
static uint8_t crc7(const uint8_t packet[6]) {
    uint8_t crc=0;
    for (unsigned i=0;i<5;++i) {
        uint8_t b=packet[i];
        for (unsigned bit=0;bit<8;++bit) {
            bool mix=((crc&0x40u)!=0u)!=((b&0x80u)!=0u);
            crc=(uint8_t)((crc<<1)&0x7fu);
            if (mix)crc^=9;
            b<<=1;
        }
    }
    return (uint8_t)((crc<<1)|1u);
}
static void block(const uint8_t *data,size_t n,bool bad) {
    push(0xfe);
    for(size_t i=0;i<n;++i)push(data[i]);
    uint16_t crc=crc16(data,n);
    if(bad)crc^=1;
    push((uint8_t)(crc>>8));push((uint8_t)crc);
}
static void complete_command(void) {
    uint8_t n=command_packet[0]&0x3f;
    uint32_t arg=((uint32_t)command_packet[1]<<24)|
                 ((uint32_t)command_packet[2]<<16)|
                 ((uint32_t)command_packet[3]<<8)|command_packet[4];
    if(n>=64)abort();
    ++cmd_count[n];
    if(n==24 || n==25 || n==38 || n==42)++write_commands;
    if(command_packet[5]!=crc7(command_packet) ||
       (n==0 && arg) ||
       (n==8 && arg!=0x1aa) ||
       (n==41 && arg!=0x40000000u) ||
       (n==17 && arg!=123) ||
       (n==24 && arg!=123)) abort();
    switch(n) {
    case 0: push(1);break;
    case 8:
        push(is("bad-cmd8")?5:1);
        push(0);push(0);push(1);push(0xaa);break;
    case 55: push(1);break;
    case 41: push(is("init-timeout") || cmd_count[41]<3?1:0);break;
    case 58:
        push(0);push(is("bad-ocr")?0x40:0xc0);
        push(0xff);push(0x80);push(0);break;
    case 9: {
        uint8_t csd[16]={0};
        csd[0]=0x40;csd[7]=0;csd[8]=0x12;csd[9]=0x34;
        if(is("unsupported-csd"))csd[0]=0;
        push(0);
        if(!is("no-token"))block(csd,16,is("bad-csd-crc"));
        break;
    }
    case 59: push(0);break;
    case 24: push(0);awaiting_write_token=true;break;
    case 13: push(is("bad-cmd13")?4:0);push(0);break;
    case 17: {
        uint8_t payload[512];
        for(unsigned i=0;i<512;++i)payload[i]=(uint8_t)(i*17u+3u);
        push(is("read-command-error")?4:0);
        if(!is("read-no-token"))block(payload,512,is("bad-data-crc"));
        break;
    }
    default: abort();
    }
}
static uint8_t transfer(uint8_t sent) {
    if(!selected)return 0xff;
    if(response_pos<response_size)return response[response_pos++];
    if(write_remaining) {
        written[514-write_remaining]=sent;
        if(--write_remaining==0) {
            uint16_t actual=crc16(written,512);
            uint16_t wire=((uint16_t)written[512]<<8)|written[513];
            if(actual!=wire)abort();
            push(is("bad-write-response")?0x0b:0x05);
            if(is("stuck-busy")) busy_forever=true;
            else { push(0);push(0xff); }
        }
        return 0xff;
    }
    if(awaiting_write_token) {
        if(sent==0xfe) { awaiting_write_token=false;write_remaining=514; }
        return 0xff;
    }
    if(busy_forever)return 0;
    if(command_bytes || (sent&0xc0u)==0x40u) {
        command_packet[command_bytes++]=sent;
        if(command_bytes==6) { command_bytes=0;complete_command(); }
        return 0xff;
    }
    return 0xff;
}
bool spi_is_readable(spi_inst_t *s) {
    (void)s;
    if(is("stall-read"))return false;
    hw.dr=transfer((uint8_t)hw.dr);
    return true;
}

#define CHECK(x) do {if(!(x)){fprintf(stderr,"%s:%d: %s\n",scenario,__LINE__,#x);return 1;}}while(0)
int main(int argc,char **argv) {
    if(argc!=2)return 2;
    scenario=argv[1];
    uint64_t sectors=0;
    uint8_t data[512]={0};
    idle_setup=true;
    bw_sd_media_init_idle();
    CHECK(cs_output && cs_high && cs_pull_up && !selected && sd_bus_events==0);
    CHECK(init_baud==0 && cmd_count[0]==0);
    idle_setup=false;
    CHECK(!bw_sd_media_read(123,data));
    bw_sd_media_close();
    bool opened=bw_sd_media_open(&sectors);
    bool expect_open=!(is("bad-cmd8")||is("bad-ocr")||is("bad-csd-crc")||
                       is("no-token")||is("stall-write")||is("stall-read")||
                       is("init-timeout")||is("unsupported-csd")||is("stall-reset")||is("stall-timer"));
    CHECK(opened==expect_open);
    if(opened) {
        CHECK(!bw_sd_media_read((uint32_t)sectors,data));
        CHECK(!bw_sd_media_write((uint32_t)sectors,data));
        CHECK(!bw_sd_media_read(123,NULL));
        bool read=bw_sd_media_read(123,data);
        CHECK(read==!(is("bad-data-crc")||is("read-no-token")||is("read-command-error")));
        if(!read)CHECK(!bw_sd_media_read(123,data));
        if(read)for(unsigned i=0;i<512;++i)CHECK(data[i]==(uint8_t)(i*17u+3u));
        if(read) {
            bool write=bw_sd_media_write(123,data);
            CHECK(write==!(is("bad-write-response")||is("stuck-busy")||is("bad-cmd13")));
            if(!write)CHECK(!bw_sd_media_write(123,data));
        }
        CHECK(sectors==((uint64_t)0x1234+1)*1024);
        CHECK(fast_baud==4000000);
        bw_sd_media_close();
        CHECK(!bw_sd_media_read(123,data));
    } else CHECK(sectors==0);
    CHECK(init_baud==(is("stall-reset")?0u:250000u));
    CHECK(hw.dmacr==0);
    CHECK(!selected && cs_output && cs_high && cs_pull_up);
    if(!is("stall-write")&&!is("stall-read")&&!is("stall-reset")&&!is("stall-timer")) {
        CHECK(cmd_count[0]==1);
        if(!is("bad-cmd8"))CHECK(cmd_count[8]==1);
        if(expect_open || is("bad-csd-crc") || is("no-token") || is("unsupported-csd")) {
            CHECK(cmd_count[55]==3 && cmd_count[41]==3);
            CHECK(cmd_count[58]==1 && cmd_count[9]==1);
        }
        if(opened)CHECK(cmd_count[17]==1);
        if(opened)CHECK(cmd_count[59]==1);
        if(is("init-timeout"))CHECK(cmd_count[41]>3 && cmd_count[41]<1500);
    }
    puts("PASS SPI SDHC model");
    return 0;
}
