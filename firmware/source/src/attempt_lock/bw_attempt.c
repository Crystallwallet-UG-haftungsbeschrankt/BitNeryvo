#include "bw_attempt.h"
#include <string.h>
#define SLOTS 8u
static uint32_t get32(const uint8_t*p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static uint64_t get64(const uint8_t*p){return get32(p)|((uint64_t)get32(p+4)<<32);}
static void put32(uint8_t*p,uint32_t x){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(x>>(8*i));}
static void put64(uint8_t*p,uint64_t x){put32(p,(uint32_t)x);put32(p+4,(uint32_t)(x>>32));}
static uint32_t crc(const uint8_t*p,size_t n){uint32_t c=UINT32_MAX;while(n--){c^=*p++;for(unsigned i=0;i<8;i++)c=(c>>1)^((0u-(c&1u))&UINT32_C(0xedb88320));}return ~c;}
static bool blank(const uint8_t*p,size_t n){while(n--)if(*p++!=255)return false;return true;}
static bool clock_ok(bw_attempt*c,uint64_t now){
    if(!c || !c->initialized || c->failed)return false;
    if(now<c->last_ms || now>UINT64_MAX-BW_ATTEMPT_WAIT_MS){c->failed=true;return false;}
    c->last_ms=now;return true;
}
static bool read_page(bw_attempt*c,unsigned sector,unsigned page,uint8_t*out){return c->io.read(c->io.ctx,sector,page,out);}
static void encode(uint8_t d[256],uint8_t m[256],uint64_t seq,uint32_t count,bool pending){
    memset(d,255,256);memcpy(d,"BWATT001",8);put32(d+8,1);put32(d+12,pending?1u:0u);
    put64(d+16,seq);put32(d+24,count);put32(d+28,~count);uint32_t sum=crc(d,32);put32(d+32,sum);put32(d+36,~sum);
    memset(m,255,256);memcpy(m,"BWACM001",8);put64(m+8,seq);put32(m+16,sum);put32(m+20,~sum);
    sum=crc(m,24);put32(m+24,sum);put32(m+28,~sum);
}
static bool marker(const uint8_t m[256],uint64_t*seq,uint32_t*sum){
    *seq=get64(m+8);*sum=get32(m+16);
    return !memcmp(m,"BWACM001",8) && *seq && get32(m+20)==~*sum &&
        get32(m+24)==crc(m,24) && get32(m+28)==~get32(m+24) && blank(m+32,224);
}
static bool data_ok(const uint8_t d[256],uint64_t seq,uint32_t sum,uint32_t*count){
    *count=get32(d+24);
    return !memcmp(d,"BWATT001",8) && get32(d+8)==1 && get32(d+12)<=1 &&
        get64(d+16)==seq && *count<=BW_ATTEMPT_LIMIT && get32(d+28)==~*count &&
        get32(d+32)==sum && get32(d+36)==~sum && crc(d,32)==sum && blank(d+40,216);
}
static bool append(bw_attempt*c,uint32_t count,bool pending){
    if(c->generation==UINT64_MAX)return false;
    if(!c->persistent){c->generation++;c->failures=count;return true;}
    uint8_t d[256],m[256],check[256];unsigned sector=c->sector,slot=c->generation?c->slot+1:0;
    for(;slot<SLOTS;slot++) {
        if(!read_page(c,sector,slot*2,d) || !read_page(c,sector,slot*2+1,m))return false;
        if(blank(d,256)&&blank(m,256))break;
    }
    if(slot==SLOTS){
        sector^=1u;slot=0;
        /* Current committed sector remains intact through erase+publication. */
        if(!c->io.erase(c->io.ctx,sector))return false;
        for(unsigned p=0;p<16;p++)if(!read_page(c,sector,p,check)||!blank(check,256))return false;
    }
    uint64_t next=c->generation+1;
    encode(d,m,next,count,pending);
    if(!c->io.program(c->io.ctx,sector,slot*2,d) || !read_page(c,sector,slot*2,check) || memcmp(d,check,256))return false;
    if(!c->io.program(c->io.ctx,sector,slot*2+1,m) || !read_page(c,sector,slot*2+1,check) || memcmp(m,check,256))return false;
    c->sector=sector;c->slot=slot;c->generation=next;c->failures=count;return true;
}
bw_attempt_status bw_attempt_init(bw_attempt*c,const bw_attempt_io*io,uint64_t now){
    if(!c)return BW_ATTEMPT_INVALID;
    memset(c,0,sizeof(*c));
    if(now>UINT64_MAX-BW_ATTEMPT_WAIT_MS){c->failed=true;return BW_ATTEMPT_INVALID;}
    c->last_ms=now;
    if(!io){c->initialized=true;return BW_ATTEMPT_READY;}
    if(!io->read || !io->erase || !io->program)return BW_ATTEMPT_INVALID;
    c->io=*io;c->persistent=true;
    uint8_t d[256],m[256];uint64_t bad=0;bool all_blank=true;
    for(unsigned sector=0;sector<2;sector++)for(unsigned slot=0;slot<SLOTS;slot++){
        if(!read_page(c,sector,slot*2,d)||!read_page(c,sector,slot*2+1,m)){c->failed=true;return BW_ATTEMPT_IO;}
        all_blank&=blank(d,256)&&blank(m,256);
        uint64_t seq;uint32_t sum,count;
        if(!marker(m,&seq,&sum))continue; /* not published */
        if(!data_ok(d,seq,sum,&count)){if(seq>bad)bad=seq;continue;}
        if(seq==c->generation){c->failed=true;return BW_ATTEMPT_IO;}
        if(seq>c->generation){c->generation=seq;c->failures=count;c->sector=sector;c->slot=slot;}
    }
    if(!c->generation){c->failed=!all_blank;return all_blank?BW_ATTEMPT_UNINITIALIZED:BW_ATTEMPT_IO;}
    if(bad>=c->generation){c->failed=true;return BW_ATTEMPT_IO;}
    c->initialized=true;
    if(c->failures>=BW_ATTEMPT_LIMIT){c->deadline_ms=now+BW_ATTEMPT_WAIT_MS;return BW_ATTEMPT_LOCKED;}
    return BW_ATTEMPT_READY;
}
bw_attempt_status bw_attempt_format(bw_attempt*c,const bw_attempt_io*io,uint64_t now){
    bw_attempt_status status=bw_attempt_init(c,io,now);
    if(!io || status!=BW_ATTEMPT_UNINITIALIZED)return BW_ATTEMPT_INVALID;
    if(!append(c,0,false)){c->failed=true;return BW_ATTEMPT_IO;}
    c->initialized=true;return BW_ATTEMPT_READY;
}
bw_attempt_status bw_attempt_tick(bw_attempt*c,uint64_t now){
    if(!clock_ok(c,now))return BW_ATTEMPT_IO;
    if(c->in_flight)return BW_ATTEMPT_ACTIVE;
    if(c->failures<BW_ATTEMPT_LIMIT)return BW_ATTEMPT_READY;
    if(now<c->deadline_ms)return BW_ATTEMPT_LOCKED;
    if(!append(c,0,false)){c->failed=true;return BW_ATTEMPT_IO;}
    c->deadline_ms=0;return BW_ATTEMPT_READY;
}
bw_attempt_status bw_attempt_begin(bw_attempt*c,uint64_t now,uint64_t*ticket){
    if(!ticket)return BW_ATTEMPT_INVALID;
    *ticket=0;
    bw_attempt_status status=bw_attempt_tick(c,now);
    if(status!=BW_ATTEMPT_READY)return status;
    c->before=c->failures;
    if(!append(c,c->before+1,true)){c->failed=true;return BW_ATTEMPT_IO;}
    c->in_flight=true;c->ticket=c->generation;*ticket=c->ticket;return BW_ATTEMPT_ACTIVE;
}
bw_attempt_status bw_attempt_finish(bw_attempt*c,uint64_t ticket,bw_attempt_outcome result,uint64_t now){
    if(!clock_ok(c,now))return BW_ATTEMPT_IO;
    if(!c->in_flight || !ticket || ticket!=c->ticket || (unsigned)result>BW_ATTEMPT_CANCEL)return BW_ATTEMPT_INVALID;
    if(result!=BW_ATTEMPT_WRONG && !append(c,result==BW_ATTEMPT_SUCCESS?0:c->before,false)){c->failed=true;return BW_ATTEMPT_IO;}
    c->in_flight=false;c->ticket=0;
    if(c->failures>=BW_ATTEMPT_LIMIT){c->deadline_ms=now+BW_ATTEMPT_WAIT_MS;return BW_ATTEMPT_LOCKED;}
    c->deadline_ms=0;return BW_ATTEMPT_READY;
}
uint64_t bw_attempt_remaining_ms(const bw_attempt*c,uint64_t now){
    if(!c || !c->initialized || c->failed)return BW_ATTEMPT_WAIT_MS;
    if(c->in_flight || c->failures<BW_ATTEMPT_LIMIT)return 0;
    if(now<c->last_ms)return BW_ATTEMPT_WAIT_MS;
    return now<c->deadline_ms?c->deadline_ms-now:0;
}
