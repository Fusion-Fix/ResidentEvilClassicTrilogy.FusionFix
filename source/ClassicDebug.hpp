#pragma once
#ifdef ASI_OVERLAY
#include <cstdint>

namespace ClassicDebug
{
    struct Player
    {
        int16_t& health;
        int maximum;
        int32_t* position;
        int16_t* local;
        const uint8_t* room;
        uint8_t* ammo;
        int capacity;
        uint32_t* ticks;
        int* interval;
        bool movable;
        uint8_t* reserve = nullptr;
        int ticksPerMinute = 1800;
        int reserveLimit = 99;
    };

    void Update(Player player);
    bool Live();
}
#endif
