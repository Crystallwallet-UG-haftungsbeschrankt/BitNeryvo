/* SPDX-License-Identifier: Apache-2.0
 * Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS */
#include "glitch_guard.h"
#include <stddef.h>

static bool fail(bw_glitch_state *state) {
    if (state != NULL) state->phase = BW_GLITCH_FAILED;
    return false;
}
static bool profile_ok(const bw_glitch_snapshot *s) {
    /* Only the lab and existing production OTP profiles. Enabling glitch OTP
     * later needs a separately reviewed migration, not silent acceptance. */
    return (s->critical == 0u || s->critical == 7u) && s->disarm == 0u &&
        s->sensitivity == 0u && s->trig_status == 0u &&
        s->lposc == BW_GLITCH_LPOSC_DEFAULT;
}
static bool matches(const bw_glitch_snapshot *s, uint32_t critical,
                    uint32_t arm, uint32_t lock) {
    return profile_ok(s) && s->critical == critical && s->arm == arm && s->lock == lock;
}
static bool write_checked(const bw_glitch_io *io, uint32_t critical,
                          bw_glitch_register reg, uint32_t value,
                          uint32_t arm, uint32_t lock) {
    bw_glitch_snapshot s;
    return io->write(io->context, reg, value) && io->read(io->context, &s) &&
        matches(&s, critical, arm, lock);
}
bool bw_glitch_prepare(bw_glitch_state *state, const bw_glitch_io *io) {
    if (state == NULL || io == NULL || io->read == NULL || io->write == NULL ||
        state->phase != BW_GLITCH_COLD) return fail(state);
    state->phase = BW_GLITCH_PREPARING;
    bw_glitch_snapshot s;
    if (!io->read(io->context, &s) || !profile_ok(&s)) return fail(state);
    state->critical = s.critical;
    if (s.arm == 0u && s.lock == 1u) {
        /* Already locked in exactly our profile: never try to overwrite it. */
    } else if (s.lock == 0u && (s.arm == BW_GLITCH_ARM_NO || s.arm == 0u)) {
        if (s.arm == BW_GLITCH_ARM_NO &&
            (!write_checked(io, s.critical, BW_GLITCH_WRITE_DISARM, 0u, BW_GLITCH_ARM_NO, 0u) ||
             !write_checked(io, s.critical, BW_GLITCH_WRITE_SENSITIVITY, 0u, BW_GLITCH_ARM_NO, 0u) ||
             !write_checked(io, s.critical, BW_GLITCH_WRITE_ARM, 0u, 0u, 0u))) return fail(state);
        if (!write_checked(io, s.critical, BW_GLITCH_WRITE_LOCK, 1u, 0u, 1u)) return fail(state);
    } else {
        return fail(state);
    }
    /* Fresh complete check also covers the already-locked/no-write path. */
    if (!io->read(io->context, &s) || !matches(&s, state->critical, 0u, 1u)) return fail(state);
    state->phase = BW_GLITCH_READY;
    return true;
}
bool bw_glitch_boundary(bw_glitch_state *state, const bw_glitch_io *io) {
    bw_glitch_snapshot s;
    if (state == NULL || state->phase != BW_GLITCH_READY || io == NULL || io->read == NULL ||
        !io->read(io->context, &s) || !matches(&s, state->critical, 0u, 1u)) return fail(state);
    return true;
}
