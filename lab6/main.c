#include "spi.h"
#define STATUS_REG 0x04u

static enum result bridge_ready(void)
{
    const uint8_t tx[] = {0x21, STATUS_REG, 0};
    uint8_t rx[3];
    for (unsigned i = 0; i < 100; ++i) {
        delay_us(100);
        enum result rc = exchange(tx, rx, sizeof tx);
        if (rc != OK) return rc;
        switch (rx[2]) {
            case 0xF0: return OK;
            case 0xF1:
            case 0xF2: return NACK;
            case 0xF3: break;
            case 0xF8: return TIMEOUT;
            default: return IO_ERROR;
        }
    }
    return BUSY;
}

enum result sensor_transfer(uint8_t reg, uint8_t *data, size_t count, int reading)
{
    if (count == 0 || count > 12 || !data) return IO_ERROR;
    uint8_t tx[16] = {0}, rx[16];
    size_t length;
    if (reading) {
        tx[0] = 0x02; /* write register index, repeated START, read */
        tx[1] = 1;
        tx[2] = (uint8_t)count;
        tx[3] = ADDR_WRITE;
        tx[4] = reg;
        tx[5] = ADDR_READ;
        length = 6;
    } else {
        tx[0] = 0x00;
        tx[1] = (uint8_t)(count + 1);
        tx[2] = ADDR_WRITE;
        tx[3] = reg;
        for (size_t i = 0; i < count; ++i) tx[4 + i] = data[i];
        length = count + 4;
    }
    enum result rc = exchange(tx, rx, length);
    if (rc != OK) return rc;
    rc = bridge_ready();
    if (rc != OK || !reading) return rc;
    tx[0] = 0x06;
    for (size_t i = 1; i <= count; ++i) tx[i] = 0;
    rc = exchange(tx, rx, count + 1);
    if (rc == OK)
        for (size_t i = 0; i < count; ++i) data[i] = rx[i + 1];
    return rc;
}
