#include "ui/marquee.h"

#include <stdbool.h>

enum {
    MILLISECONDS_PER_SECOND = 1000,
    LYRIC_LEAD_MAX_MS = 280,
    LYRIC_TAIL_MAX_MS = 520,
    LYRIC_MAX_OVERFLOW_PX = 4096,
    LYRIC_MIN_SPEED_PX_PER_S = 45,
    LYRIC_MIN_FRAME_MS = 14
};

static uint32_t frame_wait_ms;
static bool frame_paced;

static bool scrolls(MarqueeTiming timing, int text_width, int view_width)
{
    return text_width > view_width && timing.speed_px_per_s > 0;
}

static uint32_t cycle_ms(MarqueeTiming timing, int text_width)
{
    uint32_t distance_px = (uint32_t)(text_width + timing.gap_px);
    return timing.pause_ms + distance_px * MILLISECONDS_PER_SECOND / timing.speed_px_per_s;
}

static uint32_t pixels_after(MarqueeTiming timing, uint32_t phase_ms)
{
    if (phase_ms < timing.pause_ms) {
        return 0;
    }
    uint64_t travelled = (uint64_t)(phase_ms - timing.pause_ms) * timing.speed_px_per_s;
    return (uint32_t)(travelled / MILLISECONDS_PER_SECOND);
}

uint32_t marquee_wait_ms(MarqueeTiming timing, int text_width, int view_width, uint32_t elapsed_ms)
{
    if (!scrolls(timing, text_width, view_width)) {
        return 0;
    }
    uint32_t cycle = cycle_ms(timing, text_width);
    uint32_t phase_ms = elapsed_ms % cycle;
    uint64_t next_px = (uint64_t)pixels_after(timing, phase_ms) + 1;
    uint32_t speed = timing.speed_px_per_s;
    uint64_t next_ms = timing.pause_ms + (next_px * MILLISECONDS_PER_SECOND + speed - 1) / speed;
    return (uint32_t)(next_ms < cycle ? next_ms : cycle) - phase_ms;
}

void marquee_frame_request(uint32_t wait_ms)
{
    if (frame_wait_ms == 0 || wait_ms < frame_wait_ms) {
        frame_wait_ms = wait_ms;
    }
}

int marquee_offset(MarqueeTiming timing, int text_width, int view_width, uint32_t elapsed_ms)
{
    if (!scrolls(timing, text_width, view_width)) {
        return 0;
    }
    marquee_frame_request(marquee_wait_ms(timing, text_width, view_width, elapsed_ms));
    return (int)pixels_after(timing, elapsed_ms % cycle_ms(timing, text_width));
}

int marquee_lyric_offset(int text_width, int view_width, uint32_t elapsed_ms, uint32_t span_ms)
{
    int raw_overflow = text_width - view_width;
    if (raw_overflow <= 0 || span_ms == 0) {
        return 0;
    }
    uint32_t overflow = raw_overflow > LYRIC_MAX_OVERFLOW_PX ? (uint32_t)LYRIC_MAX_OVERFLOW_PX
                                                             : (uint32_t)raw_overflow;
    uint32_t lead = span_ms / 5 < LYRIC_LEAD_MAX_MS ? span_ms / 5 : LYRIC_LEAD_MAX_MS;
    uint32_t tail = span_ms / 4 < LYRIC_TAIL_MAX_MS ? span_ms / 4 : LYRIC_TAIL_MAX_MS;
    uint32_t window = span_ms - lead - tail;
    uint32_t natural = overflow * MILLISECONDS_PER_SECOND / LYRIC_MIN_SPEED_PX_PER_S;
    uint32_t travel = window < natural ? window : natural;
    if (travel == 0) {
        return (int)overflow;
    }
    if (elapsed_ms < lead) {
        marquee_frame_request(lead - elapsed_ms);
        return 0;
    }
    uint32_t active = elapsed_ms - lead;
    if (active >= travel) {
        return (int)overflow;
    }
    uint32_t offset = active * overflow / travel;
    uint32_t next_ms = ((offset + 1) * travel + overflow - 1) / overflow;
    uint32_t wait = next_ms > active ? next_ms - active : 1;
    marquee_frame_request(wait < LYRIC_MIN_FRAME_MS ? LYRIC_MIN_FRAME_MS : wait);
    return (int)offset;
}

void marquee_frame_pace(uint32_t wait_ms)
{
    marquee_frame_request(wait_ms);
    frame_paced = true;
}

bool marquee_frame_paced(void)
{
    return frame_paced;
}

void marquee_frame_start(void)
{
    frame_wait_ms = 0;
    frame_paced = false;
}

uint32_t marquee_frame_wait_ms(void)
{
    return frame_wait_ms;
}
