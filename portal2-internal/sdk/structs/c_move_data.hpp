#pragma once
#include "sdk/misc/vec_t.hpp"
#include "sdk/misc/ang_t.hpp"
#include <cstddef>
#include <cstdint>

// CMoveData layout (Source engine / Portal 2)
// @note: vec3_t has no arithmetic operators; all math done manually.
class c_move_data {
public:
    // bit 0: m_bFirstRunOfFunctions
    // bit 1: m_bGameCodeMovedPlayer
    std::uint8_t m_pad0[0x4];
    // EntityHandle_t / CBaseHandle (4 bytes). Low 12 bits = entity index.
    std::uintptr_t m_nPlayerHandle;   // 0x04
    std::uint8_t m_pad4[0x4];         // impulse 0x08 (skip)
    ang_t m_vecViewAngles;            // 0x0c
    std::uint8_t m_pad8[0xc];         // abs view angles 0x18 .. buttons 0x24
    std::uint8_t m_pad8b[0x8];        // buttons 0x24 + old buttons 0x28 (skip)
    float m_flForwardMove;            // 0x2c
    float m_flSideMove;               // 0x30
    float m_flUpMove;                 // 0x34
    float m_flMaxSpeed;               // 0x38
    float m_flClientMaxSpeed;         // 0x3c
    vec3_t m_vecVelocity;             // 0x40
    ang_t m_vecAngles;                // 0x4c
    std::uint8_t m_pad9[0x44];        // old angles 0x58 .. m_bConstraintPastRadius 0x98 (pad to 0x9c)
    vec3_t m_vecAbsOrigin;            // 0x9c
    // size 0xa8

    bool get_game_code_moved_player() const {
        return (reinterpret_cast<const std::uint8_t*>(this)[0] & 0x2) != 0;
    }

    void set_game_code_moved_player(bool val) {
        if (val)
            reinterpret_cast<std::uint8_t*>(this)[0] |= 0x2;
        else
            reinterpret_cast<std::uint8_t*>(this)[0] &= ~0x2;
    }

    // handle low 12 bits -> entity index
    int player_index() const {
        return static_cast<int>(m_nPlayerHandle & 0xFFF);
    }
};

static_assert(offsetof(c_move_data, m_nPlayerHandle) == 0x04, "m_nPlayerHandle offset");
static_assert(offsetof(c_move_data, m_vecViewAngles) == 0x0c, "m_vecViewAngles offset");
static_assert(offsetof(c_move_data, m_flMaxSpeed) == 0x38, "m_flMaxSpeed offset");
static_assert(offsetof(c_move_data, m_vecVelocity) == 0x40, "m_vecVelocity offset");
static_assert(offsetof(c_move_data, m_vecAngles) == 0x4c, "m_vecAngles offset");
static_assert(offsetof(c_move_data, m_vecAbsOrigin) == 0x9c, "m_vecAbsOrigin offset");
static_assert(sizeof(c_move_data) == 0xa8, "c_move_data size");
