#ifndef BW_ATTEMPT_H
#define BW_ATTEMPT_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define BW_ATTEMPT_LIMIT 4u
#define BW_ATTEMPT_WAIT_MS UINT64_C(1800000)
#define BW_ATTEMPT_SECTOR_BYTES 4096u
#define BW_ATTEMPT_PAGE_BYTES 256u
#define BW_ATTEMPT_SECTOR0_OFFSET UINT32_C(0x00ffb000)
#define BW_ATTEMPT_SECTOR1_OFFSET UINT32_C(0x00ffc000)
typedef enum { BW_ATTEMPT_READY=0, BW_ATTEMPT_ACTIVE, BW_ATTEMPT_LOCKED,
    BW_ATTEMPT_IO, BW_ATTEMPT_UNINITIALIZED, BW_ATTEMPT_INVALID } bw_attempt_status;
typedef enum { BW_ATTEMPT_SUCCESS=0, BW_ATTEMPT_WRONG, BW_ATTEMPT_CANCEL } bw_attempt_outcome;
typedef struct {
    void *ctx;
    bool (*read)(void *,unsigned sector,unsigned page,uint8_t out[256]);
    bool (*erase)(void *,unsigned sector);
    bool (*program)(void *,unsigned sector,unsigned page,const uint8_t data[256]);
} bw_attempt_io;
typedef struct {
    bw_attempt_io io;
    uint64_t generation,deadline_ms,last_ms,ticket;
    uint32_t failures,before;
    unsigned sector,slot;
    bool persistent,initialized,failed,in_flight;
} bw_attempt;
/* NULL IO = explicitly volatile Legacy mode. No reset-persistence claim.
 * Persistent mode refuses erased storage; factory-only format below is explicit.
 * now_ms must be a trusted monotonic uptime clock. No secret data enters API. */
bw_attempt_status bw_attempt_init(bw_attempt *,const bw_attempt_io *,uint64_t now_ms);
/* Only new factory profile, TWO completely erased dedicated sectors. Never
 * erase or migrate an existing wallet, and never called by ordinary init. */
bw_attempt_status bw_attempt_format(bw_attempt *,const bw_attempt_io *,uint64_t now_ms);
/* ONE ticket for the entire multi-factor flow, not a ticket per factor.
 * Durable precharge precedes the first secret check. Fourth candidate remains
 * allowed and SUCCESS can clear it; partial-factor success must NOT call finish.
 * After a WRONG finish, a later PIN retry begins a new ticket even if password
 * plaintext remains quarantined. */
bw_attempt_status bw_attempt_begin(bw_attempt *,uint64_t now_ms,uint64_t *ticket);
/* SUCCESS only after complete authentication. CANCEL is trusted evidence that
 * no factor failed (e.g. abandon after correct password, before PIN result).
 * Both SUCCESS and CANCEL must persist before granting/resetting state. A reset
 * during an unfinished attempt conservatively consumes its precharge. */
bw_attempt_status bw_attempt_finish(bw_attempt *,uint64_t ticket,bw_attempt_outcome,uint64_t now_ms);
/* ACTIVE is distinct from LOCKED: never abort a correct 4th login because its
 * provisional failure count is four. Wrong/reset converts it to a real lock. */
bw_attempt_status bw_attempt_tick(bw_attempt *,uint64_t now_ms);
uint64_t bw_attempt_remaining_ms(const bw_attempt *,uint64_t now_ms);
#endif
