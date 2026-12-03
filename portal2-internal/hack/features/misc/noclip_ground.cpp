#include "misc.hpp"

#include "hack/cfg/opts.hpp"
#include "sdk/structs/c_move_data.hpp"
#include "sdk/portal.hpp"
#include "util/input/input.hpp"
#include <cmath>

namespace hack::features::misc {
    // noclip_ground state
    namespace noclip_ground_state {
        inline bool active = false;
        inline float locked_z = 0.f;
        inline bool impulse_applied = false;
        inline bool toggle_prev = false;
        inline char original_move_type = 1; // MOVETYPE_WALK
    } // namespace noclip_ground_state

    // vector helpers (vec3_t / ang_t have no arithmetic operators)
    static inline vec3_t vec_sub(const vec3_t& a, const vec3_t& b) {
        return { a.x - b.x, a.y - b.y, a.z - b.z };
    }
    static inline float vec_dot(const vec3_t& a, const vec3_t& b) {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }
    static inline float vec_len(const vec3_t& v) {
        return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    }
    static inline vec3_t vec_mul(const vec3_t& v, float s) {
        return { v.x * s, v.y * s, v.z * s };
    }
    static inline bool vec_normalize(const vec3_t& v, vec3_t& out) {
        float l = vec_len(v);
        if (l < 1e-6f) {
            out = { 0.f, 0.f, 0.f };
            return false;
        }
        float inv = 1.f / l;
        out = { v.x * inv, v.y * inv, v.z * inv };
        return true;
    }

    // angles -> forward vector (horizontal only, z = 0)
    static inline void angle_horizontal_forward(const ang_t& angles, vec3_t& forward) {
        const float deg2rad = 3.14159265358979323846f / 180.f;
        float yaw = angles.y * deg2rad;
        float sy = std::sin(yaw), cy = std::cos(yaw);
        forward.x = cy;
        forward.y = sy;
        forward.z = 0.f;
    }

    void noclip_ground(c_move_data* move) {
        if (!opts::noclip_ground_enabled || !move)
            return;

        // only local player
        if (!portal::engine_client || !portal::global_vars)
            return;
        int local_idx = portal::engine_client->get_local_player();
        if (move->player_index() != local_idx)
            return;

        // determine armed state
        bool armed = true;
        if (opts::noclip_ground_toggle) {
            const int key = opts::noclip_ground_key;
            bool key_down = (key > 0 && key < 256) &&
                            util::input::get(key).m_state != util::input::e_button_state::idle;
            if (key_down && !noclip_ground_state::toggle_prev)
                noclip_ground_state::active = !noclip_ground_state::active;
            noclip_ground_state::toggle_prev = key_down;
            armed = noclip_ground_state::active;
        }
        else {
            const int key = opts::noclip_ground_key;
            armed = (key > 0 && key < 256) &&
                    util::input::get(key).m_state != util::input::e_button_state::idle;
            noclip_ground_state::active = armed;
        }

        // get server-side player entity to change movetype
        c_base_entity* server_local = portal::entitylist ? portal::entitylist->get_client_entity(local_idx) : nullptr;

        if (!armed) {
            // restore original movetype when deactivating
            if (noclip_ground_state::active && server_local) {
                __try {
                    server_local->set_move_type(noclip_ground_state::original_move_type);
                } __except (EXCEPTION_EXECUTE_HANDLER) {
                }
                noclip_ground_state::original_move_type = 1;
            }
            noclip_ground_state::active = false;
            noclip_ground_state::impulse_applied = false;
            return;
        }

        // activate: save original movetype and set NOCLIP (8)
        if (!noclip_ground_state::active && server_local) {
            __try {
                noclip_ground_state::original_move_type = server_local->get_move_type();
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                noclip_ground_state::original_move_type = 1;
            }
            __try {
                server_local->set_move_type(8); // MOVETYPE_NOCLIP
            } __except (EXCEPTION_EXECUTE_HANDLER) {
            }
        }
        noclip_ground_state::active = true;

        // get player origin and velocity
        vec3_t origin = move->m_vecAbsOrigin;
        vec3_t velocity = move->m_vecVelocity;

        // apply impulse on rising edge of activation
        if (!noclip_ground_state::impulse_applied) {
            // apply forward impulse in view direction
            vec3_t fwd;
            angle_horizontal_forward(move->m_vecViewAngles, fwd);
            float impulse = opts::noclip_ground_jump_impulse;
            if (impulse > 0.f) {
                velocity.x += fwd.x * impulse;
                velocity.y += fwd.y * impulse;
                // small upward nudge to clear ground slightly
                velocity.z = 50.f;
            }
            noclip_ground_state::impulse_applied = true;
            noclip_ground_state::locked_z = origin.z;
        }

        // lock height: don't fall below locked_z (noclip without flying up/down)
        if (origin.z < noclip_ground_state::locked_z - 5.f) {
            origin.z = noclip_ground_state::locked_z;
        }

        // zero out vertical velocity so we don't fly up or fall down
        velocity.z = 0.f;

        // write back
        move->m_vecAbsOrigin = origin;
        move->m_vecVelocity = velocity;
    }
} // namespace hack::features::misc
