#ifdef ASI_OVERLAY
#include "ClassicDebug.hpp"
#include <cmath>
#include <format>

namespace ClassicDebug
{
    namespace
    {
        using Point = std::array<float, 3>;
        std::mutex guard;
        std::atomic_bool live = false;
        bool infiniteHealth = false, infiniteAmmo = false;
        int room = -1, cut = 0, savedRoom = -1;
        Point position{}, saved{};
        bool move = false, movable = false;
        int health = 0, maximum = 0, ammo = 0, capacity = 0;
        int requestedHealth = -1, requestedAmmo = -1, requestedTime = -1;
        int minutes = 0, reserve = 0, requestedReserve = -1, reserveLimit = 99;
        bool speedChanged = false;
        bool hasClock = false, hasSpeed = false;
        float speed = 1.0f;
        ULONGLONG updated = 0;

        void Draw(asi_overlay::OverlayUI& ui)
        {
            live = true;
            const std::lock_guard lock(guard);
            if (!updated || GetTickCount64() - updated > 750)
            {
                ui.Value("Player", "Waiting for gameplay");
                return;
            }
            if (ui.Section("Player"))
            {
                float hp = float(health) / maximum;
                if (ui.Percent("Health", hp, 0.01f, 1.0f))
                    requestedHealth = std::max(1, int(std::round(hp * maximum)));
                ui.Toggle("Infinite health", infiniteHealth, "Refills health each player update. Does not prevent scripted deaths.");
                ui.Toggle("Infinite ammo", infiniteAmmo, "Refills the equipped firearm.");
                if (capacity)
                {
                    const char* format = capacity == 100 ? "%d%%" : "%d rounds";
                    if (ui.SliderInt("Loaded ammo", ammo, 0, capacity, format, "Ammunition in the equipped weapon."))
                        requestedAmmo = ammo;
                }
                else
                    ui.Value("Loaded ammo", "Equip a firearm");
                if (reserve)
                {
                    const char* format = reserveLimit == 100 ? "%d%%" : "%d rounds";
                    if (ui.SliderInt("Spare ammo", reserve, 1, reserveLimit, format, "Ammo stack for the current weapon or a handgun."))
                        requestedReserve = reserve;
                }
                else
                    ui.Value("Spare ammo", "No compatible ammo stack");
            }
            if (ui.Section("Location"))
            {
                ui.Value("Room", std::format("Stage {} / Room {:02X}", (room >> 8) + 1, room & 255));
                ui.Value("Camera cut", std::format("Cut {}", cut + 1));
                if (movable)
                {
                    if (ui.Coordinates("Position", position[0], position[1], position[2], "Room coordinates. Use a clear spot on the same floor."))
                        move = true;
                    if (ui.Button("Save position", nullptr, "Save"))
                    {
                        saved = position;
                        savedRoom = room;
                    }
                    if (room == savedRoom)
                    {
                        ui.Coordinates("Saved position", saved[0], saved[1], saved[2]);
                        if (ui.Button("Teleport to saved position", nullptr, "Go"))
                        {
                            position = saved;
                            move = true;
                        }
                    }
                }
                else
                    ui.Value("Position", std::format("{}, {}, {}", position[0], position[1], position[2]));
            }
            if ((hasClock || hasSpeed) && ui.Section("Game"))
            {
                float value = float(minutes);
                if (hasClock && ui.Slider("Game time", value, 0, 5999, 1, std::format("{:02}:{:02}", minutes / 60, minutes % 60)))
                    requestedTime = int(value);
                if (hasSpeed)
                {
                    speedChanged |= ui.Percent("Game speed", speed, 0.25f, 2.0f);
                    if (ui.Button("Normal speed", nullptr, "Reset"))
                    {
                        speed = 1.0f;
                        speedChanged = true;
                    }
                }
            }
        }
    }

    bool Live() { return live.load(); }

    void Update(Player p)
    {
        const std::lock_guard lock(guard);
        const auto now = GetTickCount64();
        const int key = p.room[0] * 256 + p.room[1];
        if (room != key || now - updated > 750 || p.health <= 0 || p.maximum <= 0)
        {
            move = false;
            requestedReserve = requestedHealth = requestedAmmo = requestedTime = savedRoom = -1;
        }
        if (p.health <= 0 || p.maximum <= 0)
        {
            updated = 0;
            return;
        }
        updated = now;
        room = key;
        cut = p.room[2];
        movable = p.movable;
        maximum = p.maximum;
        if (infiniteHealth || requestedHealth > 0)
            p.health = int16_t(infiniteHealth ? maximum : std::min(requestedHealth, maximum));
        health = p.health;
        capacity = p.ammo ? p.capacity : 0;
        if (capacity)
        {
            if (infiniteAmmo || requestedAmmo >= 0)
                *p.ammo = uint8_t(infiniteAmmo ? capacity : std::min(requestedAmmo, capacity));
            ammo = *p.ammo;
        }
        reserveLimit = p.reserveLimit;
        if (p.reserve && requestedReserve > 0 && requestedReserve <= reserveLimit)
            *p.reserve = uint8_t(requestedReserve);
        reserve = p.reserve ? *p.reserve : 0;
        requestedReserve = -1;
        for (auto v : position)
            if (!std::isfinite(v) || v < -32768 || v > 32767) move = false;
        for (int i = 0; i < 3; ++i)
        {
            if (move && movable)
                p.position[i] = p.local[i] = int16_t(std::round(position[i]));
            position[i] = float(p.position[i]);
        }
        move = false;
        hasClock = p.ticks != nullptr;
        if (hasClock)
        {
            if (requestedTime >= 0)
                *p.ticks = requestedTime * p.ticksPerMinute + *p.ticks % p.ticksPerMinute;
            minutes = *p.ticks / p.ticksPerMinute;
        }
        hasSpeed = p.interval != nullptr;
        if (hasSpeed && speedChanged)
        {
            *p.interval = int(std::round(33.0f / speed));
            speedChanged = false;
        }
        requestedHealth = requestedAmmo = requestedTime = -1;
    }
}
#endif
