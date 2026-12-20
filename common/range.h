#ifndef RANGE_H
#define RANGE_H
#include <stdint.h>
#include <stddef.h>

#define ADDR_WRITE 0x52u
#define ADDR_READ  0x53u
enum result { OK, BUSY, TIMEOUT, IO_ERROR, LOST, NACK, WRONG_ID, BAD_MAP, INVALID_RANGE };
void console_init(void);
void delay_us(uint32_t us);
enum result bus_init(void);
enum result sensor_transfer(uint8_t reg, uint8_t *data, size_t count, int reading);
enum result range_init(void);
enum result range_read(uint16_t *mm);
#endif
