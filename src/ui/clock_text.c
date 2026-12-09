#include "clock_text.h"
#include <errno.h>

int clock_text_format(uint8_t hour, uint8_t minute, char *buffer, size_t buffer_size) {

    if (buffer == NULL) {
        return -EINVAL; // caller must provide output storage
    }

    if (hour > 23U || minute > 59U) {
        return -ERANGE; // reject invalid hours or minutes
    }

    size_t required_bytes = hour < 10U ? 5U : 6U; // include the string terminator

    if (buffer_size < required_bytes) {
        return -ENOSPC; // preserve the buffer when the text will not fit
    }

    size_t index = 0U;

    if (hour >= 10U) {
        buffer[index++] = (char)('0' + hour / 10U); // optional hour tens digit
    }

    buffer[index++] = (char)('0' + hour % 10U); // hour ones digit
    buffer[index++] = ':';
    buffer[index++] = (char)('0' + minute / 10U); // minute tens digit
    buffer[index++] = (char)('0' + minute % 10U); // minute ones digit
    buffer[index] = '\0'; // mark the end of the string

    return 0;
}