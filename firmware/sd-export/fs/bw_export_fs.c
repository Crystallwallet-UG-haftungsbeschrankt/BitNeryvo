/* Copyright (c) 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS. */
#include "bw_export_fs.h"
#include "../media/bw_sd_media_backend.h"
#include "fatfs/ff.h"
#include "fatfs/diskio.h"
#include <stdio.h>
#include <string.h>

#if FF_FS_READONLY || FF_USE_LFN != 1 || FF_VOLUMES != 1 || FF_MAX_SS != 512
#error Unexpected export FatFs configuration
#endif

enum { MAX_IO_SECTORS=8192, MAX_SCAN_SECTORS=65536, MAX_WALK_STEPS=16384, MAX_OP_MS=2500,
       MAX_SESSION_MS=45000, MAX_FILE_BYTES=512, MAX_DIR_NUMBER=128 };
static const char *const filenames[6]={
    "descriptors.txt", "sparrow-descriptor.txt", "receive-descriptor.txt",
    "change-descriptor.txt", "account-xpub.txt", "manifest.json"
};
static FATFS volume;
static uint8_t readback[512];
static uint64_t sectors;
static uint64_t write_start, write_end;
static bool write_bounds_ready;
static uint32_t session_start, operation_start, operation_limit_ms;
static unsigned io_budget, walk_budget, next_file;
static bool media_ready, session_ready;
static char temp_dir[13], final_dir[13];
static bw_card_authorized permission;
static void clear_bytes(void *value, size_t length) {
    volatile uint8_t *p=(volatile uint8_t *)value;
    while (length--) *p++=0;
}
static uint16_t little16(const uint8_t *p) { return (uint16_t)(p[0]|((uint16_t)p[1]<<8)); }
static uint32_t little32(const uint8_t *p) {
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}

static void begin_operation(void) {
    operation_start=bw_sd_milliseconds();
    operation_limit_ms=MAX_OP_MS;
    io_budget=MAX_IO_SECTORS;
    walk_budget=MAX_WALK_STEPS;
}
static void begin_scan(void) {
    begin_operation();
    operation_limit_ms=30000;
    io_budget=MAX_SCAN_SECTORS;
}
int bw_export_fs_guard(void) {
    if (!media_ready || !permission || !permission() || !walk_budget ||
        (uint32_t)(bw_sd_milliseconds()-session_start)>=MAX_SESSION_MS ||
        (uint32_t)(bw_sd_milliseconds()-operation_start)>=operation_limit_ms) return 0;
    --walk_budget;
    return 1;
}
static bool allowed(void) {
    return media_ready && permission && permission() &&
        (uint32_t)(bw_sd_milliseconds()-session_start)<MAX_SESSION_MS &&
        (uint32_t)(bw_sd_milliseconds()-operation_start)<operation_limit_ms;
}
DSTATUS disk_status(BYTE drive) { return drive==0 && media_ready ? 0 : STA_NOINIT; }
DSTATUS disk_initialize(BYTE drive) { return disk_status(drive); }
DRESULT disk_read(BYTE drive, BYTE *dst, LBA_t lba, UINT count) {
    if (drive || !dst || !count || count>io_budget ||
        (uint64_t)lba+count>sectors || !allowed()) return RES_ERROR;
    io_budget-=count;
    for (UINT i=0; i<count; ++i)
        if (!allowed() || !bw_sd_media_read((uint32_t)lba+i,dst+(size_t)i*512)) return RES_ERROR;
    return RES_OK;
}
DRESULT disk_write(BYTE drive, const BYTE *src, LBA_t lba, UINT count) {
    if (drive || !src || !count || count>io_budget ||
        !write_bounds_ready || (uint64_t)lba<write_start ||
        (uint64_t)lba+count>write_end ||
        (uint64_t)lba+count>sectors || !allowed()) return RES_ERROR;
    io_budget-=count;
    for (UINT i=0; i<count; ++i)
        if (!allowed() || !bw_sd_media_write((uint32_t)lba+i,src+(size_t)i*512)) return RES_ERROR;
    return RES_OK;
}
DRESULT disk_ioctl(BYTE drive, BYTE command, void *buffer) {
    (void)buffer;
    return disk_status(drive)==0 && command==CTRL_SYNC && allowed() ? RES_OK : RES_ERROR;
}
void bw_export_fs_close(void) {
    session_ready=false;
    next_file=0;
    permission=NULL;
    f_mount(NULL,"",0);
    /* The volume and readback window can contain prior card metadata. */
    clear_bytes(&volume,sizeof volume);
    clear_bytes(readback,sizeof readback);
    if (media_ready) bw_sd_media_close();
    media_ready=false;
    sectors=0;
    write_bounds_ready=false;
    write_start=write_end=0;
    memset(temp_dir,0,sizeof temp_dir);
    memset(final_dir,0,sizeof final_dir);
}
static bool path_for(char out[48], const char *name) {
    int n=snprintf(out,48,"%s/%s",temp_dir,name);
    return n>0 && n<48;
}
static bool checked_geometry(void) {
    uint8_t sector[512];
    if (!allowed() || !bw_sd_media_read(0,sector) ||
        sector[510]!=0x55 || sector[511]!=0xaa) return false;
    uint64_t limit=sectors;
    if (volume.volbase) {
        bool found=false;
        uint64_t chosen_start=0, chosen_end=0;
        for (unsigned i=0; i<4; ++i) {
            const uint8_t *p=sector+446+16*i;
            uint8_t type=p[4];
            uint64_t start=little32(p+8), count=little32(p+12);
            if (!type || !count) continue;
            uint64_t end=start+count;
            if (!start || end>sectors) return false;
            if (start==volume.volbase) {
                if (found || (type!=0x0b && type!=0x0c)) return false;
                found=true; chosen_start=start; chosen_end=end;
            }
        }
        if (!found) return false;
        for (unsigned i=0; i<4; ++i) {
            const uint8_t *p=sector+446+16*i;
            uint64_t start=little32(p+8), count=little32(p+12);
            if (!p[4] || !count || start==chosen_start) continue;
            if (start<chosen_end && chosen_start<start+count) return false;
        }
        limit=chosen_end;
        /* Both MBR scans are complete; the same sector buffer can hold VBR. */
        if (!bw_sd_media_read((uint32_t)volume.volbase,sector)) return false;
    }
    /* With volbase zero, FatFs validated sector 0 as FAT32 VBR. Its boot-code
     * bytes may occupy the offset normally used by an MBR partition table. */
    if (sector[510]!=0x55 || sector[511]!=0xaa ||
        little16(sector+11)!=512 || sector[13]!=volume.csize ||
        little16(sector+14)==0 ||
        (little16(sector+48)==1 && little16(sector+14)<2) ||
        sector[16]!=volume.n_fats ||
        little16(sector+17)!=0 || little16(sector+19)!=0 ||
        little16(sector+22)!=0 || little16(sector+40)!=0 ||
        little16(sector+42)!=0 ||
        little32(sector+36)!=volume.fsize ||
        little32(sector+44)!=volume.dirbase ||
        volume.dirbase<2 || volume.dirbase>=volume.n_fatent) return false;
    uint64_t volume_end=(uint64_t)volume.volbase+little32(sector+32);
    uint64_t fatbase=(uint64_t)volume.volbase+little16(sector+14);
    uint64_t database=fatbase+(uint64_t)volume.n_fats*volume.fsize;
    uint64_t data_end=database+(uint64_t)(volume.n_fatent-2)*volume.csize;
    bool valid=little32(sector+32)!=0 && volume_end<=limit &&
        volume.fatbase==fatbase && volume.database==database &&
        data_end<=volume_end && (uint64_t)volume.fsize*128>=volume.n_fatent;
    if (!valid) return false;
    if (write_bounds_ready)
        return write_start==volume.volbase && write_end==volume_end;
    write_start=volume.volbase;
    write_end=volume_end;
    write_bounds_ready=true;
    return true;
}
static bool fat_entry_free(uint32_t cluster) {
    uint32_t sector=cluster/128u, slot=cluster%128u;
    if (sector>=volume.fsize) return false;
    if (disk_read(0,readback,volume.fatbase+sector,1)!=RES_OK ||
        (little32(readback+4*slot)&0x0fffffffu)!=0) return false;
    if (volume.n_fats==2 &&
        (disk_read(0,readback,volume.fatbase+volume.fsize+sector,1)!=RES_OK ||
         (little32(readback+4*slot)&0x0fffffffu)!=0)) return false;
    return true;
}
static bool locate_free_cluster(void) {
    /* Ignore FSInfo free-count/next-cluster hints: they may be stale or
     * malicious. Read FAT sectors once, not one get_fat() call per cluster. */
    begin_scan();
    for (uint32_t fat_sector=0; fat_sector<volume.fsize; ++fat_sector) {
        if (!allowed() || disk_read(0,readback,volume.fatbase+fat_sector,1)!=RES_OK) return false;
        for (unsigned slot=0; slot<128; ++slot) {
            uint64_t candidate=(uint64_t)fat_sector*128u+slot;
            if (candidate<2) continue;
            if (candidate>=volume.n_fatent) return false;
            uint32_t cluster=(uint32_t)candidate;
            if ((little32(readback+4*slot)&0x0fffffffu)==0) {
                if (!fat_entry_free(cluster)) {
                    if (disk_read(0,readback,volume.fatbase+fat_sector,1)!=RES_OK) return false;
                    continue;
                }
                volume.last_clst=cluster-1;
                return true;
            }
        }
    }
    return false;
}
static bool fresh_mount(void) {
    uint32_t previous=volume.last_clst;
    f_mount(NULL,"",0); /* Drop FatFs window: subsequent f_read hits the card. */
    begin_operation();
    if (f_mount(&volume,"",1)!=FR_OK || volume.fs_type!=FS_FAT32 ||
        !checked_geometry()) return false;
    if (previous>=2 && previous<volume.n_fatent) {
        volume.last_clst=previous;
        return true;
    }
    return locate_free_cluster();
}
bool bw_export_fs_open(bw_card_authorized gate, char directory[9]) {
    bw_export_fs_close();
    if (!gate || !directory || !gate()) return false;
    directory[0]=0;
    permission=gate;
    session_start=bw_sd_milliseconds();
    if (!bw_sd_media_open(&sectors)) goto fail;
    if (!sectors || sectors>UINT32_MAX) goto fail;
    media_ready=true;
    begin_operation();
    if (f_mount(&volume,"",1)!=FR_OK || volume.fs_type!=FS_FAT32 ||
        !checked_geometry()) goto fail;
    if (!locate_free_cluster()) goto fail;
    for (unsigned number=1; number<=MAX_DIR_NUMBER; ++number) {
        if (snprintf(final_dir,sizeof final_dir,"0:/BITN%04u",number)!=11 ||
            snprintf(temp_dir,sizeof temp_dir,"0:/BWTM%04u",number)!=11) goto fail;
        FILINFO info;
        begin_operation();
        if (!allowed()) goto fail;
        FRESULT a=f_stat(final_dir,&info);
        if (a!=FR_OK && a!=FR_NO_FILE) goto fail;
        FRESULT b=f_stat(temp_dir,&info);
        if (b!=FR_OK && b!=FR_NO_FILE) goto fail;
        if (a==FR_OK || b==FR_OK) continue;
        begin_operation();
        if (f_mkdir(temp_dir)!=FR_OK) goto fail;
        if (!fresh_mount()) goto fail;
        begin_operation();
        if (f_stat(temp_dir,&info)!=FR_OK || !(info.fattrib&AM_DIR)) goto fail;
        memcpy(directory,final_dir+3,9);
        next_file=0;
        session_ready=true;
        return true;
    }
fail:
    bw_export_fs_close();
    return false;
}
bool bw_export_fs_file(unsigned index, const char *data, size_t length) {
    if (!session_ready || index!=next_file || index>=6 || !data || !length ||
        length>MAX_FILE_BYTES) goto fail;
    char path[48];
    if (!path_for(path,filenames[index])) goto fail;
    FIL file;
    UINT amount=0;
    begin_operation();
    if (f_open(&file,path,FA_WRITE|FA_CREATE_NEW)!=FR_OK) goto fail;
    bool ok=f_write(&file,data,(UINT)length,&amount)==FR_OK && amount==length;
    if (ok) ok=f_sync(&file)==FR_OK;
    if (f_close(&file)!=FR_OK) ok=false;
    if (!ok) goto fail;
    if (!fresh_mount()) goto fail;
    begin_operation();
    if (f_open(&file,path,FA_READ)!=FR_OK) goto fail;
    ok=f_size(&file)==length && f_read(&file,readback,(UINT)length,&amount)==FR_OK &&
       amount==length && !memcmp(readback,data,length);
    if (f_close(&file)!=FR_OK) ok=false;
    if (!ok) goto fail;
    ++next_file;
    if (next_file==6) {
        begin_operation();
        if (!allowed() || f_rename(temp_dir,final_dir)!=FR_OK) goto fail;
        if (!fresh_mount()) goto fail;
        FILINFO info;
        begin_operation();
        if (f_stat(final_dir,&info)!=FR_OK || !(info.fattrib&AM_DIR)) goto fail;
    }
    return true;
fail:
    bw_export_fs_close();
    return false;
}
