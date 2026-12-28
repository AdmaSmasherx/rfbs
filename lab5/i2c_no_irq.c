/* K1921VG015, polled master following the NIIET i2c_no_irq transfer model. */
#include "../vendor/K1921VG015.h"
#include "board.h"
#include "range.h"

#define CLEAR I2C_CTL0_CLRST_Msk
#define PINS ((1u << 12) | (1u << 13))
#define LIMIT (10000u * TICKS_PER_US)

enum result bus_init(void)
{
    RCU->CGCFGAHB |= RCU_CGCFGAHB_GPIOCEN_Msk;
    RCU->RSTDISAHB |= RCU_RSTDISAHB_GPIOCEN_Msk;
    RCU->CGCFGAPB |= RCU_CGCFGAPB_I2CEN_Msk;
    RCU->RSTDISAPB |= RCU_RSTDISAPB_I2CEN_Msk;
    GPIOC->OUTENCLR = PINS;
    GPIOC->OUTMODE_bit.PIN12 = GPIO_OUTMODE_PIN0_OD;
    GPIOC->OUTMODE_bit.PIN13 = GPIO_OUTMODE_PIN0_OD;
    GPIOC->ALTFUNCNUM_bit.PIN12 = 1;
    GPIOC->ALTFUNCNUM_bit.PIN13 = 1;
    GPIOC->ALTFUNCSET = PINS;
    I2C->CTL1 = 0;
    I2C->CTL3 = 0;
    I2C->CTL1 = (40u << I2C_CTL1_SCLFRQ_Pos) | I2C_CTL1_ENABLE_Msk;
    I2C->TOPR = 127;
    I2C->CST_bit.TOCDIV = I2C_CST_TOCDIV_Div16;
    return OK;
}

static enum result idle(void)
{
    uint32_t start = timer_now();
    while ((I2C->CST & I2C_CST_BB_Msk) || (I2C->CTL0 & I2C_CTL0_STOP_Msk)) {
        if (timer_now() - start >= LIMIT) return BUSY;
    }
    return OK;
}

static enum result event(uint32_t expected)
{
    uint32_t start = timer_now();
    do {
        if (I2C->CST & I2C_CST_TOERR_Msk) return IO_ERROR;
        uint32_t state = I2C->ST;
        if (!(state & I2C_ST_INT_Msk)) continue;
        uint32_t mode = state & I2C_ST_MODE_Msk;
        if (mode == expected) return OK;
        if (mode == I2C_ST_MODE_IDLARL) return LOST;
        if (mode == I2C_ST_MODE_MTADNA || mode == I2C_ST_MODE_MRADNA ||
            mode == I2C_ST_MODE_MTDANA) return NACK;
        return IO_ERROR;
    } while (timer_now() - start < LIMIT);
    return TIMEOUT;
}

static enum result send_byte(uint8_t value, uint32_t expected)
{
    I2C->SDA = value;
    I2C->CTL0 = CLEAR;
    return event(expected);
}

enum result sensor_transfer(uint8_t reg, uint8_t *data, size_t count, int reading)
{
    if (!count || !data) return IO_ERROR;
    uint8_t tx[] = {ADDR_WRITE, reg, ADDR_READ};
    uint8_t rx[12];
    if (count > sizeof rx) return IO_ERROR;
    enum result status = idle();
    if (status != OK) return status;
    I2C->CTL0 = I2C_CTL0_START_Msk;
    status = event(I2C_ST_MODE_STDONE);
    if (status == OK) status = send_byte(tx[0], I2C_ST_MODE_MTADPA);
    if (status == OK) status = send_byte(tx[1], I2C_ST_MODE_MTDAPA);
    if (status == OK && reading) {
        I2C->CTL0 = I2C_CTL0_START_Msk | CLEAR;
        status = event(I2C_ST_MODE_RSDONE);
        if (status == OK) status = send_byte(tx[2], I2C_ST_MODE_MRADPA);
        for (size_t i = 0; status == OK && i < count; ++i) {
            int last = i + 1 == count;
            I2C->CTL0 = CLEAR | (last ? I2C_CTL0_ACK_Msk : 0);
            status = event(last ? I2C_ST_MODE_MRDANA : I2C_ST_MODE_MRDAPA);
            if (status == OK) rx[i] = (uint8_t)I2C->SDA;
        }
    } else {
        for (size_t i = 0; status == OK && i < count; ++i)
            status = send_byte(data[i], I2C_ST_MODE_MTDAPA);
    }
    if (status == LOST) {
        I2C->CTL0 = CLEAR;
    } else if (status == OK || status == NACK) {
        I2C->CTL0 = I2C_CTL0_STOP_Msk | CLEAR;
        if (idle() != OK) return BUSY;
    } else {
        I2C->CTL1 = 0;
    }
    if (status == OK && reading)
        for (size_t i = 0; i < count; ++i) data[i] = rx[i];
    return status;
}
