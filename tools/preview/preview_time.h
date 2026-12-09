#ifndef GLASS_PREVIEW_TIME_H
#define GLASS_PREVIEW_TIME_H

#include <stdbool.h>
#include <stdint.h>

bool preview_get_local_time(uint8_t *hour, uint8_t *minute); // read the laptop's local hour and minute

#endif
