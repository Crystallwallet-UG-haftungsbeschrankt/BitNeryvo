#ifndef PICO_STDLIB_HOST_STUB_H
#define PICO_STDLIB_HOST_STUB_H
#include <stdint.h>
#define GPIO_OUT 1
#define GPIO_FUNC_SPI 2
typedef uint64_t absolute_time_t;
uint32_t time_us_32(void);
absolute_time_t get_absolute_time(void);
uint32_t to_ms_since_boot(absolute_time_t);
void sleep_ms(uint32_t);
void gpio_init(unsigned);
void gpio_put(unsigned, int);
void gpio_set_dir(unsigned, int);
void gpio_set_function(unsigned, int);
void gpio_pull_up(unsigned);
void gpio_deinit(unsigned);
#endif
