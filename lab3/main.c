#include "board.h"
#include "frames.h"

#ifdef PREVIEW
#define CLK_PIN 12u
#define DIO_PIN 13u
#define STEP_US 250000u
#define IS_BUS 0u
#else
#define CLK_PIN 2u
#define DIO_PIN 3u
#define STEP_US 100u
#define IS_BUS 1u
#endif
#define HOLD_US 1000000u
volatile uint32_t nack_count;

static void stop_after_nack(void)
{
    /* From ACK high: lower CLK first, then pull DIO low and issue STOP. */
    static const unsigned levels[][2] = {{0, 1}, {0, 0}, {1, 0}, {1, 1}};
    for (unsigned i = 0; i < 4; ++i) {
        write_pair(CLK_PIN, DIO_PIN, levels[i][0], levels[i][1]);
        wait_until(timer_now() + STEP_US * TICKS_PER_US);
    }
}

static unsigned play(unsigned frame)
{
    unsigned ack = 0;
    uint32_t deadline = timer_now();
    for (unsigned step = 0; step < FRAME_STEPS; ++step) {
        unsigned clk = sequence_bit(clk_bytes[frame], step);
        unsigned dio = sequence_bit(dio_bytes[frame], step);
        write_pair(CLK_PIN, DIO_PIN, IS_BUS ? clk : !clk, IS_BUS ? dio : !dio);
        deadline += STEP_US * TICKS_PER_US;
        wait_until(deadline);
        if (IS_BUS && ack < sizeof ack_steps && step == ack_steps[ack]) {
            if (read_pin(DIO_PIN)) {
                ++nack_count;
                stop_after_nack();
                return 0;
            }
            ++ack;
        }
    }
    return 1;
}

int main(void)
{
    unsigned frame = 0;
    board_init(CLK_PIN, DIO_PIN, IS_BUS);
    for (;;) {
        if (play(frame))
            frame = (frame + 1u) % FRAME_COUNT;
        wait_until(timer_now() + HOLD_US * TICKS_PER_US);
    }
}
