#ifndef RFBS_BOARD_H
#define RFBS_BOARD_H
#include <stdint.h>
void board_init(unsigned pin_a, unsigned pin_b, unsigned open_drain);
void write_pair(unsigned pin_a, unsigned pin_b, unsigned level_a, unsigned level_b);
unsigned read_pin(unsigned pin);
uint32_t timer_now(void);
void wait_until(uint32_t deadline);
#define TICKS_PER_US 16u /* 16 MHz external crystal on NIIET-DEV-K1921VG015 */
static inline unsigned sequence_bit(const uint8_t *bytes, unsigned step)
{
    return (bytes[step / 8u] >> (7u - step % 8u)) & 1u;
}
#endif
