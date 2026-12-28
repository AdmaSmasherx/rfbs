/* SPI0 polling, manual chip select, SC18IS600 in mode 3. */
#include "../vendor/K1921VG015.h"
#include "board.h"
#include "range.h"

#define CS (1u << 1)
#define LIMIT (10000u * TICKS_PER_US)
#define CLOCK_REG 0x02u


#include "spi.h"

enum result bus_init(void)
{
    RCU->CGCFGAHB |= RCU_CGCFGAHB_GPIOBEN_Msk | RCU_CGCFGAHB_SPI0EN_Msk;
    RCU->RSTDISAHB |= RCU_RSTDISAHB_GPIOBEN_Msk | RCU_RSTDISAHB_SPI0EN_Msk;
    RCU->SPICLKCFG[0].SPICLKCFG = RCU_SPICLKCFG_CLKEN_Msk |
        RCU_SPICLKCFG_RSTDIS_Msk |
        (RCU_SPICLKCFG_CLKSEL_HSE << RCU_SPICLKCFG_CLKSEL_Pos);
    GPIOB->ALTFUNCCLR = CS;
    GPIOB->DATAOUTSET = CS;
    GPIOB->OUTMODE &= ~0xFFu;
    GPIOB->OUTENSET = (1u << 0) | CS | (1u << 3);
    GPIOB->OUTENCLR = 1u << 2;
    GPIOB->ALTFUNCNUM_bit.PIN0 = 1;
    GPIOB->ALTFUNCNUM_bit.PIN2 = 1;
    GPIOB->ALTFUNCNUM_bit.PIN3 = 1;
    GPIOB->ALTFUNCSET = (1u << 0) | (1u << 2) | (1u << 3);
    SPI0->CR1 = 0;
    SPI0->CPSR = 32; /* 16 MHz / 32 = 500 kHz */
    SPI0->CR0 = 7u | SPI_CR0_SPO_Msk | SPI_CR0_SPH_Msk;
    SPI0->CR1 = SPI_CR1_SSE_Msk;
    delay_us(100);
    const uint8_t clock[] = {0x20, CLOCK_REG, 19};
    uint8_t response[3];
    return exchange(clock, response, sizeof clock);
}

enum result exchange(const uint8_t *tx, uint8_t *rx, size_t count)
{
    uint32_t start = timer_now();
    GPIOB->DATAOUTCLR = CS;
    delay_us(2);
    for (size_t i = 0; i < count; ++i) {
        while (!(SPI0->SR & SPI_SR_TNF_Msk))
            if (timer_now() - start >= LIMIT) goto timeout;
        SPI0->DR = tx[i];
        while (!(SPI0->SR & SPI_SR_RNE_Msk))
            if (timer_now() - start >= LIMIT) goto timeout;
        rx[i] = (uint8_t)SPI0->DR;
    }
    while (SPI0->SR & SPI_SR_BSY_Msk)
        if (timer_now() - start >= LIMIT) goto timeout;
    delay_us(2);
    GPIOB->DATAOUTSET = CS;
    delay_us(10);
    return OK;
timeout:
    GPIOB->DATAOUTSET = CS;
    SPI0->CR1 = 0;
    return TIMEOUT;
}

