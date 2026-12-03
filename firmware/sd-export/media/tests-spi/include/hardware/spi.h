#ifndef SPI_HOST_STUB_H
#define SPI_HOST_STUB_H
#include <stdbool.h>
#include <stdint.h>
typedef struct { int tag; } spi_inst_t;
typedef struct { uint32_t dr, dmacr, cr1; } spi_hw_t;
#define SPI_RESET_NUM(s) 1u
#define SPI_SSPCR1_SSE_BITS 2u
#define SPI_CPOL_0 0
#define SPI_CPHA_0 0
#define SPI_MSB_FIRST 0
extern spi_inst_t *spi1;
spi_hw_t *spi_get_hw(spi_inst_t *);
bool spi_is_writable(spi_inst_t *);
bool spi_is_readable(spi_inst_t *);
uint32_t spi_init(spi_inst_t *, uint32_t);
void spi_deinit(spi_inst_t *);
uint32_t spi_set_baudrate(spi_inst_t *, uint32_t);
void spi_set_format(spi_inst_t *, unsigned, int, int, int);
#endif
