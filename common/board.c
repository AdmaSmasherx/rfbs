#include "../vendor/K1921VG015.h"
#include "board.h"

void board_init(unsigned pin_a, unsigned pin_b, unsigned open_drain)
{
    const uint32_t pins = (1u << pin_a) | (1u << pin_b);
    const uint32_t modes = (3u << (2u * pin_a)) | (3u << (2u * pin_b));
    const uint32_t od = (1u << (2u * pin_a)) | (1u << (2u * pin_b));
    FLASH->CTRL_bit.LAT = 3;
    RCU->SYSCLKCFG = RCU_SYSCLKCFG_SRC_HSECLK << RCU_SYSCLKCFG_SRC_Pos;
    while (RCU->CLKSTAT_bit.SRC != RCU_CLKSTAT_SRC_HSECLK) { }
    RCU->CGCFGAHB |= RCU_CGCFGAHB_GPIOAEN_Msk;
    RCU->RSTDISAHB |= RCU_RSTDISAHB_GPIOAEN_Msk;
    GPIOA->ALTFUNCCLR = pins;
    GPIOA->OUTENCLR = pins;
    GPIOA->QUALCLR = pins;
    GPIOA->DATAOUTSET = pins;  /* Idle high: LEDs off / bus released. */
    GPIOA->OUTMODE = (GPIOA->OUTMODE & ~modes) | (open_drain ? od : 0u);
    if (!open_drain)
        GPIOA->OUTENSET = pins;
}

void write_pair(unsigned pin_a, unsigned pin_b, unsigned level_a, unsigned level_b)
{
    /* This application alone writes GPIOA. Both levels change in one bus write. */
    uint32_t mask = (1u << pin_a) | (1u << pin_b);
    GPIOA->DATAOUT = (GPIOA->DATAOUT & ~mask) | (level_a << pin_a) | (level_b << pin_b);
}

unsigned read_pin(unsigned pin)
{
    return (GPIOA->DATA >> pin) & 1u;
}

uint32_t timer_now(void)
{
    /* Low word of the CLINT MTIME register, from the K1921VG015 SDK. */
    return *(volatile const uint32_t *)0x0200BFF8u;
}

void wait_until(uint32_t deadline)
{
    /* All requested intervals are shorter than half the 32-bit timer range. */
    while ((int32_t)(timer_now() - deadline) < 0) { }
}
