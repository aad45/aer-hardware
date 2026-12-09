#ifndef GLASS_CLOCK_H
#define GLASS_CLOCK_H

#include <stdbool.h>
#include <stdint.h>

struct glass_clock {
    uint64_t unix_seconds_at_sync; // known time, in seconds since the Unix epoch
    uint64_t monotonic_ms_at_sync; // elapsed-time counter when that time was recorded
    bool is_set; // true only after receiving a valid time
};

int glass_clock_init(struct glass_clock *clock); // initialize or reset the clock to an unset state
int glass_clock_set(struct glass_clock *clock, uint64_t unix_seconds, uint64_t monotonic_ms); // store a known time and its elapsed-time reference
int glass_clock_get(const struct glass_clock *clock, uint64_t monotonic_ms, uint64_t *unix_seconds); // calculate the current time from the saved reference
int glass_clock_ms_until_next_second(const struct glass_clock *clock, uint64_t monotonic_ms, uint32_t *delay_ms); // calculate the wait until the next clock second

#endif