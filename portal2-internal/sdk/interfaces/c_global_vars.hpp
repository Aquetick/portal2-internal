#pragma once
#include <cstdint>


class c_global_vars {
private:
    std::uint8_t __pad[0x10];
public:
    float m_frametime;            // 0x10
    std::int32_t m_max_clients;   // 0x14
    std::int32_t m_tickcount;     // 0x18
    float m_interval_per_tick;    // 0x1c
};
