#include "misc.hpp"

#include "hack/cfg/opts.hpp"
#include "../../menu/menu.hpp"
#include "sdk/interfaces/c_engine_client.hpp"
#include "sdk/structs/c_move_data.hpp"
#include "sdk/portal.hpp"
#include "util/input/input.hpp"
#include <cmath>
#include <Windows.h>

// vector helpers (vec3_t / ang_t have no arithmetic operators)
static inline vec3_t vec_mul(const vec3_t& v, float s) {
    return { v.x * s, v.y * s, v.z * s };
}

// returns true when movement bindings (B/R/Z) should be allowed to fire
bool can_use_movement_bindings() {
    // NeverLuck menu must be closed
    if (menu::opened)
        return false;

    if (!portal::engine_client)
        return false;

    // game must not be paused
    if (portal::engine_client->is_paused())
        return false;

    // console / chat must not be open
    if (portal::engine_client->is_console_visible())
        return false;

    // game window must be in foreground
    HWND foreground = GetForegroundWindow();
    if (!foreground)
        return false;

    static HWND game_window = FindWindowA("Valve001", nullptr);
    if (game_window && foreground != game_window)
        return false;

    return true;
}

namespace hack::features::misc {
    // air dash state (shared between create_move and ProcessMovement)
    namespace air_dash_state {
        inline bool dash_pending = false;
        inline vec3_t dash_direction{ 0.f, 0.f, 0.f };
        inline float dash_impulse = 0.f;
        inline int cooldown_ticks_left = 0;
        inline bool prev_key_down = false;
    } // namespace air_dash_state

    // angles -> forward vector (full 3D, includes pitch)
    static inline void angle_forward_full(const ang_t& angles, vec3_t& forward) {
        const float deg2rad = 3.14159265358979323846f / 180.f;
        float pitch = angles.x * deg2rad;
        float yaw = angles.y * deg2rad;
        float sp = std::sin(pitch), cp = std::cos(pitch);
        float sy = std::sin(yaw), cy = std::cos(yaw);
        forward.x = cp * cy;
        forward.y = cp * sy;
        forward.z = -sp;
    }

    // air dash create-move part: detect key press and store dash intent
    void air_dash(c_usercmd* cmd) {
        if (!opts::air_dash_enabled)
            return;

        if (!can_use_movement_bindings())
            return;

        if (!portal::players::local.get())
            return;

        auto* local = portal::players::local.operator->();
        if (!local)
            return;

        const int key = opts::air_dash_key;
        if (key < 1 || key > 255)
            return;

        bool key_down = util::input::get(key).m_state != util::input::e_button_state::idle;

        // handle cooldown
        if (air_dash_state::cooldown_ticks_left > 0) {
            air_dash_state::cooldown_ticks_left--;
        }

        // single tap detection (rising edge)
        bool just_pressed = key_down && !air_dash_state::prev_key_down;
        air_dash_state::prev_key_down = key_down;

        if (!just_pressed || air_dash_state::cooldown_ticks_left > 0)
            return;

        // compute dash direction from view angles (full 3D)
        vec3_t fwd;
        angle_forward_full(cmd->m_viewangles, fwd);

        // store dash intent for ProcessMovement to apply to velocity
        air_dash_state::dash_pending = true;
        air_dash_state::dash_direction = fwd;
        air_dash_state::dash_impulse = opts::air_dash_impulse;
        air_dash_state::cooldown_ticks_left = opts::air_dash_cooldown_ticks;
    }

    // air dash apply part: apply stored dash intent to velocity in ProcessMovement
    void air_dash_apply(c_move_data* move) {
        if (!opts::air_dash_enabled || !move)
            return;

        if (!air_dash_state::dash_pending)
            return;

        // apply impulse to velocity in dash direction
        vec3_t impulse_vec = vec_mul(air_dash_state::dash_direction, air_dash_state::dash_impulse);
        move->m_vecVelocity = {
            move->m_vecVelocity.x + impulse_vec.x,
            move->m_vecVelocity.y + impulse_vec.y,
            move->m_vecVelocity.z + impulse_vec.z,
        };

        air_dash_state::dash_pending = false;
    }
} // namespace hack::features::misc
