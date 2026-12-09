#ifndef GLASS_CLOCK_TEXT_H
#define GLASS_CLOCK_TEXT_H

#include <stddef.h>
#include <stdint.h>

int clock_text_format(uint8_t hour, uint8_t minute, char *buffer, size_t buffer_size); // format the status clock without a leading hour zero

#endif