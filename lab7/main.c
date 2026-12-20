#include "board.h"

#define PWM_PIN 4u
#define PERIOD_US 20000u
#define LEFT_US 1000u
#define RIGHT_US 2000u
#define STEPS 30u
#define FRAMES_PER_STEP (1000000u / PERIOD_US)
_Static_assert(0 < LEFT_US && LEFT_US < RIGHT_US && RIGHT_US < PERIOD_US,
               "Check pulse width settings");
_Static_assert(1000000u % PERIOD_US == 0, "Step must last one second");

static unsigned pulse_width(unsigned phase)
{
    unsigned index = (phase <= STEPS) ? phase : 2u * STEPS - phase;
    return LEFT_US + ((RIGHT_US - LEFT_US) * index + STEPS / 2u) / STEPS;
}

int main(void)
{
    board_init(PWM_PIN, PWM_PIN, 0);
    uint32_t start = timer_now();
    for (;;) {
        for (unsigned phase = 0; phase < 2u * STEPS; ++phase) {
            const unsigned pulse = pulse_width(phase) * TICKS_PER_US;
            for (unsigned frame = 0; frame < FRAMES_PER_STEP; ++frame) {
                write_pair(PWM_PIN, PWM_PIN, 1, 1);
                wait_until(start + pulse);
                write_pair(PWM_PIN, PWM_PIN, 0, 0);
                start += PERIOD_US * TICKS_PER_US;
                wait_until(start);
            }
        }
    }
}
