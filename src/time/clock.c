#include "clock.h"
#include <errno.h>
#include <stddef.h>

int glass_clock_init(struct glass_clock *clock) {

    if (clock == NULL) {
        return -EINVAL; // caller must provide clock storage
    }

    *clock = (struct glass_clock){
        .unix_seconds_at_sync = 0U,
        .monotonic_ms_at_sync = 0U,
        .is_set = false // no valid time has been supplied yet
    };

    return 0;
}

int glass_clock_set(struct glass_clock *clock, uint64_t unix_seconds, uint64_t monotonic_ms) {

    if (clock == NULL) {
        return -EINVAL; // caller must provide clock storage
    }

    *clock = (struct glass_clock){
        .unix_seconds_at_sync = unix_seconds,
        .monotonic_ms_at_sync = monotonic_ms,
        .is_set = true // a time reference has been supplied
    };

    return 0;
}

//returns 1000, not 0, preventing repeated immediate wakeups.
int glass_clock_get(const struct glass_clock *clock, uint64_t monotonic_ms, uint64_t *unix_seconds) {

    if (clock == NULL || unix_seconds == NULL) {
        return -EINVAL; // missing clock or output storage
    }

    if (clock->is_set == false) {
        return -ENODATA; // no time reference has been supplied
    }

    if (monotonic_ms < clock->monotonic_ms_at_sync) {
        return -ERANGE; // reject an earlier counter before subtracting
    }

    uint64_t elapsed_seconds = (monotonic_ms - clock->monotonic_ms_at_sync) / 1000U;

    if (elapsed_seconds > UINT64_MAX - clock->unix_seconds_at_sync) {
        return -EOVERFLOW; // the resulting time would exceed uint64_t
    }

    *unix_seconds = clock->unix_seconds_at_sync + elapsed_seconds;

    return 0;
}

int glass_clock_ms_until_next_second(const struct glass_clock *clock, uint64_t monotonic_ms, uint32_t *delay_ms) {

    if (delay_ms == NULL) {
        return -EINVAL; // caller must provide output storage
    }

    uint64_t unix_seconds = 0U;
    int result = glass_clock_get(clock, monotonic_ms, &unix_seconds);

    if (result != 0) {
        return result; // reuse the existing clock and timestamp checks
    }

    if (unix_seconds == UINT64_MAX) {
        return -EOVERFLOW; // another wall-clock second cannot be represented
    }

    uint32_t delay = (uint32_t)(1000U - (monotonic_ms - clock->monotonic_ms_at_sync) % 1000U);

    if (delay > UINT64_MAX - monotonic_ms) {
        return -EOVERFLOW; // the next elapsed-time boundary would overflow
    }

    *delay_ms = delay; // publish only after every check succeeds

    return 0;
}