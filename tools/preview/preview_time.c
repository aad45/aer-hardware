#include "preview_time.h"
#include <SDL3/SDL.h>

bool preview_get_local_time(uint8_t *hour, uint8_t *minute) {

    if (hour == NULL || minute == NULL || hour == minute) {
        SDL_Log("Local time requires two separate output bytes");
        return false;
    }

    SDL_Time ticks;

    if (SDL_GetCurrentTime(&ticks) == false) {
        SDL_Log("Reading system time failed: %s", SDL_GetError());
        return false;
    }

    SDL_DateTime local_time;

    if (SDL_TimeToDateTime(ticks, &local_time, true) == false) {
        SDL_Log("Converting local time failed: %s", SDL_GetError());
        return false;
    }

    *hour = (uint8_t) local_time.hour; // commit outputs after both operations succeed
    *minute = (uint8_t) local_time.minute;

    return true;
}
