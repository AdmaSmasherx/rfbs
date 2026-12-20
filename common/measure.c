#include <stdio.h>
#include "range.h"

int main(void)
{
    console_init();
    delay_us(20000);
    for (;;) {
        enum result status = bus_init();
        if (status == OK) status = range_init();
        if (status == OK) {
            for (;;) {
                uint16_t distance;
                status = range_read(&distance);
                if (status == OK)
                    printf("range_mm=%u\r\n", (unsigned)distance);
                else if (status == INVALID_RANGE)
                    printf("range invalid\r\n");
                else
                    break;
                delay_us(200000);
            }
        }
        printf("sensor error=%u\r\n", (unsigned)status);
        delay_us(1000000);
    }
}
