#include "board.h"

#define LED1_PIN 12u
#define LED2_PIN 13u
#define STEP_US 250000u

static const uint8_t led1[] = {0xB2, 0x6D};
static const uint8_t led2[] = {0x4D, 0x93};
_Static_assert(sizeof led1 == sizeof led2, "Sequence lengths must match");

int main(void)
{
    board_init(LED1_PIN, LED2_PIN, 0);
    uint32_t deadline = timer_now();
    for (;;) {
        for (unsigned step = 0; step < 8u * sizeof led1; ++step) {
            write_pair(LED1_PIN, LED2_PIN,
                       !sequence_bit(led1, step), !sequence_bit(led2, step));
            deadline += STEP_US * TICKS_PER_US;
            wait_until(deadline);
        }
    }
}
