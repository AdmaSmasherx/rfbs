/* VL53L0X register interface. Default tuning data: ST VL53L0X
 * vl53l0x_tuning.h. Register definitions and calibration sequence checked
 * against https://github.com/pololu/vl53l0x-arduino (VL53L0X.cpp).
 * Device must be powered up with XSHUT high, default address 0x29.
 */
#include "range.h"

#define TRY(call) do { enum result rc_ = (call); if (rc_ != OK) return rc_; } while (0)
#define TABLE(array) write_table(array, sizeof(array) / sizeof((array)[0]))

typedef struct { uint8_t reg, value; } setting;

static enum result put(uint8_t reg, uint8_t value)
{
    return sensor_transfer(reg, &value, 1, 0);
}

static enum result get(uint8_t reg, uint8_t *value)
{
    return sensor_transfer(reg, value, 1, 1);
}

static enum result write_table(const setting *pairs, size_t length)
{
    for (size_t i = 0; i < length; ++i)
        TRY(put(pairs[i].reg, pairs[i].value));
    return OK;
}

static enum result update(uint8_t reg, uint8_t clear, uint8_t set)
{
    uint8_t value;
    TRY(get(reg, &value));
    return put(reg, (value & ~clear) | set);
}

static enum result await_bits(uint8_t reg, uint8_t mask)
{
    for (unsigned i = 0; i < 200; ++i) {
        uint8_t value;
        TRY(get(reg, &value));
        if (value & mask) return OK;
        delay_us(1000);
    }
    return TIMEOUT;
}

/* Retain only the required number of usable reference SPADs. */
static enum result configure_spads(void)
{
    static const setting select[] = {
        {0x80,1},{0xFF,1},{0,0},{0xFF,6}
    };
    static const setting request[] = {
        {0xFF,7},{0x81,1},{0x80,1},{0x94,0x6B},{0x83,0}
    };
    static const setting finish[] = {
        {0xFF,1},{0,1},{0xFF,0},{0x80,0}
    };
    static const setting dynamic[] = {
        {0xFF,1},{0x4F,0},{0x4E,0x2C},{0xFF,0},{0xB6,0xB4}
    };
    uint8_t info, map[6];
    TRY(TABLE(select));
    TRY(update(0x83, 0, 4));
    TRY(TABLE(request));
    TRY(await_bits(0x83, 0xFF));
    TRY(put(0x83, 1));
    TRY(get(0x92, &info));
    TRY(put(0x81, 0));
    TRY(put(0xFF, 6));
    TRY(update(0x83, 4, 0));
    TRY(TABLE(finish));
    TRY(sensor_transfer(0xB0, map, sizeof map, 1));
    TRY(TABLE(dynamic));
    unsigned first = (info & 0x80) ? 12 : 0;
    unsigned needed = info & 0x7F;
    if (!needed) return BAD_MAP;
    for (unsigned index = 0; index < 48; ++index) {
        uint8_t *cell = &map[index / 8];
        uint8_t mask = 1u << (index % 8);
        if (index < first || needed == 0) *cell &= ~mask;
        else if (*cell & mask) --needed;
    }
    if (needed) return BAD_MAP;
    return sensor_transfer(0xB0, map, sizeof map, 0);
}

static enum result calibrate(uint8_t stage, uint8_t start)
{
    TRY(put(0x01, stage));
    TRY(put(0x00, start));
    TRY(await_bits(0x13, 7));
    TRY(put(0x0B, 1));
    return put(0x00, 0);
}

enum result range_init(void)
{
    static const setting tuning[] = {
        {0xFF,1},{0,0},{0xFF,0},{9,0},{0x10,0},{0x11,0},
        {0x24,1},{0x25,0xFF},{0x75,0},{0xFF,1},{0x4E,0x2C},{0x48,0},
        {0x30,0x20},{0xFF,0},{0x30,9},{0x54,0},{0x31,4},{0x32,3},
        {0x40,0x83},{0x46,0x25},{0x60,0},{0x27,0},{0x50,6},{0x51,0},
        {0x52,0x96},{0x56,8},{0x57,0x30},{0x61,0},{0x62,0},{0x64,0},
        {0x65,0},{0x66,0xA0},{0xFF,1},{0x22,0x32},{0x47,0x14},
        {0x49,0xFF},{0x4A,0},{0xFF,0},{0x7A,0x0A},{0x7B,0},{0x78,0x21},
        {0xFF,1},{0x23,0x34},{0x42,0},{0x44,0xFF},{0x45,0x26},
        {0x46,5},{0x40,0x40},{0x0E,6},{0x20,0x1A},{0x43,0x40},
        {0xFF,0},{0x34,3},{0x35,0x44},{0xFF,1},{0x31,4},{0x4B,9},
        {0x4C,5},{0x4D,4},{0xFF,0},{0x44,0},{0x45,0x20},{0x47,8},
        {0x48,0x28},{0x67,0},{0x70,4},{0x71,1},{0x72,0xFE},
        {0x76,0},{0x77,0},{0xFF,1},{0x0D,1},{0xFF,0},{0x80,1},
        {1,0xF8},{0xFF,1},{0x8E,1},{0,1},{0xFF,0},{0x80,0}
    };
    static const setting enter[] = {{0x80,1},{0xFF,1},{0,0}};
    static const setting leave[] = {{0,1},{0xFF,0},{0x80,0}};
    uint8_t id, stop_value;
    TRY(put(0xFF, 0));
    TRY(get(0xC0, &id));
    if (id != 0xEE) return WRONG_ID;
    TRY(update(0x89, 0, 1));
    TRY(put(0x88, 0));
    TRY(TABLE(enter));
    TRY(get(0x91, &stop_value));
    TRY(TABLE(leave));
    TRY(update(0x60, 0, 0x12));
    TRY(put(0x01, 0xFF));
    TRY(configure_spads());
    TRY(TABLE(tuning));
    TRY(put(0x0A, 4));
    TRY(update(0x84, 0x10, 0));
    TRY(put(0x0B, 1));
    TRY(calibrate(1, 0x41));
    TRY(calibrate(2, 0x01));
    TRY(put(0x01, 0xE8));
    TRY(TABLE(enter));
    TRY(put(0x91, stop_value));
    TRY(TABLE(leave));
    return put(0x00, 0x02); /* continuous back-to-back ranging */
}

enum result range_read(uint16_t *mm)
{
    uint8_t sample[12];
    TRY(await_bits(0x13, 7));
    TRY(sensor_transfer(0x14, sample, sizeof sample, 1));
    TRY(put(0x0B, 1));
    unsigned status = (sample[0] >> 3) & 0x0F;
    uint16_t value = ((uint16_t)sample[10] << 8) | sample[11];
    if (status != 11 || value == 0 || value >= 8190) return INVALID_RANGE;
    *mm = value;
    return OK;
}
