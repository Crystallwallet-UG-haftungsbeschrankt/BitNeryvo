#ifndef AUDIO_LAB_H
#define AUDIO_LAB_H

#include <stdbool.h>

/* Synchronous startup tone for the exact Waveshare RP2350-Touch-LCD-3.5.
 * Call only after board and boot checks, before wallet interaction.
 * false means setup/output failed or timed out. No wallet data enters. */
bool audio_lab_play(void (*heartbeat)(void));
/* Secure boot path only, before any wallet storage or session is loaded. */
void audio_startup_chime(void);
void audio_lab_stop(void);
void audio_lab_emergency_off(void);

#endif
