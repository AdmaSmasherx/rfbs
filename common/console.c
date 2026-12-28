/* RETARGET for newlib: printf -> _write -> UART0 TX on PA1. */
#include "../vendor/K1921VG015.h"
#include "board.h"
#include "range.h"
#include <stdio.h>

void delay_us(uint32_t us)
{
    wait_until(timer_now() + us * TICKS_PER_US);
}

void console_init(void)
{
    board_init(1, 1, 0);
    RCU->CGCFGAPB |= RCU_CGCFGAPB_UART0EN_Msk;
    RCU->RSTDISAPB |= RCU_RSTDISAPB_UART0EN_Msk;
    RCU->UARTCLKCFG[0].UARTCLKCFG = RCU_UARTCLKCFG_CLKEN_Msk |
        RCU_UARTCLKCFG_RSTDIS_Msk |
        (RCU_UARTCLKCFG_CLKSEL_HSE << RCU_UARTCLKCFG_CLKSEL_Pos);
    UART0->CR = 0;
    UART0->IBRD = 8; /* 16 MHz, 115200 baud, 8 + 44/64 */
    UART0->FBRD = 44;
    UART0->LCRH = UART_LCRH_WLEN_Msk | UART_LCRH_FEN_Msk;
    UART0->CR = UART_CR_UARTEN_Msk | UART_CR_TXE_Msk;
    GPIOA->ALTFUNCNUM_bit.PIN1 = 1;
    GPIOA->ALTFUNCSET = 1u << 1;
    setvbuf(stdout, NULL, _IONBF, 0);
}

int _write(int fd, char *buffer, int length)
{
    if (fd != 1 && fd != 2) return -1;
    for (int i = 0; i < length; ++i) {
        uint32_t start = timer_now();
        while (UART0->FR & UART_FR_TXFF_Msk) {
            if (timer_now() - start > 10000u * TICKS_PER_US)
                return i ? i : -1;
        }
        UART0->DR = (uint8_t)buffer[i];
    }
    return length;
}
