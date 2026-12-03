#ifndef RESETS_HOST_STUB_H
#define RESETS_HOST_STUB_H
#include <stdint.h>
typedef struct { uint32_t reset_done; } resets_hw_t;
extern resets_hw_t *resets_hw;
void reset_block_num(unsigned);
void unreset_block_num(unsigned);
#endif
