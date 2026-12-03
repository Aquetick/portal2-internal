#include "misc.hpp"
#include "sdk/structs/c_move_data.hpp"
#include "sdk/portal.hpp"
#include "hack/cfg/opts.hpp"
#include "util/input/input.hpp"
#include <cmath>

namespace hack::features::misc::reportal {

// ---------------------------------------------------------------------------
// vector helpers (vec3_t / ang_t have no arithmetic operators)
// ---------------------------------------------------------------------------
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

// angles -> forward vector
static inline void angle_forward(const ang_t& angles, vec3_t& forward) {
    const float deg2rad = 3.14159265358979323846f / 180.f;
    float pitch = angles.x * deg2rad;
    float yaw = angles.y * deg2rad;
    float sp = std::sin(pitch), cp = std::cos(pitch);
    float sy = std::sin(yaw), cy = std::cos(yaw);
    forward.x = cp * cy;
    forward.y = cp * sy;
    forward.z = -sp;
}

// ---------------------------------------------------------------------------
// per-call snapshot state (local player only)
// ---------------------------------------------------------------------------
struct pre_state_t {
    bool valid = false;
    int player_index = 0;
    vec3_t origin{};
    vec3_t velocity{};
    ang_t view_angles{};
    float frametime = 0.f;
    int tickcount = 0;
    float interval_per_tick = 0.f;
};

static inline pre_state_t g_pre;

static inline bool is_local_player(int player_index) {
    int local = portal::engine_client->get_local_player();
    return local >= 0 && player_index == local;
}

// called before the original ProcessMovement
void begin(c_move_data* move) {
    if (!portal::engine_client || !portal::global_vars || !move)
        return;

    int player_index = move->player_index();
    if (!is_local_player(player_index))
        return;

    g_pre.valid = true;
    g_pre.player_index = player_index;
    g_pre.origin = move->m_vecAbsOrigin;
    g_pre.velocity = move->m_vecVelocity;
    g_pre.view_angles = move->m_vecViewAngles;
    g_pre.frametime = portal::global_vars->m_frametime;
    g_pre.tickcount = portal::global_vars->m_tickcount;
    g_pre.interval_per_tick = portal::global_vars->m_interval_per_tick;
}

// called after the original ProcessMovement returns
void apply(c_move_data* move) {
    if (!opts::reportal_enabled || !g_pre.valid || !move)
        return;

    int player_index = move->player_index();
    if (!is_local_player(player_index))
        return;

    // skip respawn / trigger teleports that the game already moved
    if (move->get_game_code_moved_player()) {
        g_pre.valid = false;
        return;
    }

    // guard bind keys
    auto key_held = [](int vk) -> bool {
        if (vk < 1 || vk > 255)
            return false;
        return util::input::get(vk).m_state != util::input::e_button_state::idle;
    };

    bool boost_held = key_held(opts::reportal_boost_key);
    bool reverse_held = key_held(opts::reportal_reverse_key);

    if (!boost_held && !reverse_held) {
        g_pre.valid = false;
        return;
    }

    // detect teleport by origin discontinuity vs pre-move state
    vec3_t disp = vec_sub(move->m_vecAbsOrigin, g_pre.origin);
    float dist = vec_len(disp);
    float entry_speed = vec_len(g_pre.velocity);

    float interval = g_pre.interval_per_tick;
    if (interval <= 0.f)
        interval = 0.015f; // safe fallback (~66Hz)

    float move_threshold = entry_speed * interval * 1.5f + 24.f;
    if (move_threshold < 24.f)
        move_threshold = 24.f;

    bool teleport = false;
    if (dist > move_threshold) {
        teleport = true;
    }
    else if (entry_speed < 1.f && dist >= 24.f) {
        // stationary teleport (e.g. standing still in a portal)
        teleport = true;
    }
    else if (dist > 0.f) {
        // direction check: >60 degrees off entry velocity
        vec3_t disp_dir;
        if (vec_normalize(disp, disp_dir)) {
            vec3_t entry_dir;
            if (vec_normalize(g_pre.velocity, entry_dir)) {
                float d = vec_dot(disp_dir, entry_dir);
                if (d < 0.5f) // cos(60deg) = 0.5
                    teleport = true;
            }
        }
    }

    if (!teleport) {
        g_pre.valid = false;
        return;
    }

    // -----------------------------------------------------------------------
    // BOOST mode
    // -----------------------------------------------------------------------
    if (boost_held) {
        vec3_t exit_vel = move->m_vecVelocity;
        float exit_speed = vec_len(exit_vel);

        vec3_t exit_dir{ 0.f, 0.f, 0.f };
        if (exit_speed >= 1.f)
            vec_normalize(exit_vel, exit_dir);

        if (opts::reportal_flat_mode == 0) {
            // flat: add boost units along exit direction
            if (exit_speed >= 1.f) {
                vec3_t add = vec_mul(exit_dir, opts::reportal_flat_boost);
                move->m_vecVelocity = {
                    exit_vel.x + add.x,
                    exit_vel.y + add.y,
                    exit_vel.z + add.z,
                };
            }
            else {
                // fallback: view forward, base speed 320 + boost
                vec3_t fwd;
                angle_forward(move->m_vecViewAngles, fwd);
                float base = 320.f + opts::reportal_flat_boost;
                move->m_vecVelocity = vec_mul(fwd, base);
            }
        }
        else {
            // multiplier: multiply current exit speed
            if (exit_speed >= 1.f) {
                move->m_vecVelocity = vec_mul(exit_vel, opts::reportal_multiplier);
            }
            else {
                // fallback: view forward, base 320 * multiplier
                vec3_t fwd;
                angle_forward(move->m_vecViewAngles, fwd);
                float base = 320.f * opts::reportal_multiplier;
                move->m_vecVelocity = vec_mul(fwd, base);
            }
        }
    }

    // -----------------------------------------------------------------------
    // REVERSE mode: exit back out of the portal entered
    // -----------------------------------------------------------------------
    if (reverse_held) {
        // restore pre-teleport origin (back at the entry portal)
        move->m_vecAbsOrigin = g_pre.origin;
        move->m_vecViewAngles = g_pre.view_angles;
        move->m_vecAngles = g_pre.view_angles;

        // determine reverse direction: away from the portal surface.
        // For a floor portal (entry is mostly horizontal) -> launch straight up.
        // For other cases -> go back along the entry vector.
        vec3_t reverse_dir{ 0.f, 0.f, 0.f };
        float entry_speed = vec_len(g_pre.velocity);

        vec3_t entry_dir;
        if (vec_normalize(g_pre.velocity, entry_dir)) {
            const float horizontal = std::sqrt(entry_dir.x * entry_dir.x + entry_dir.y * entry_dir.y);
            if (horizontal > 0.707f) { // mostly horizontal (>45 deg from vertical) -> floor portal
                reverse_dir = { 0.f, 0.f, 1.f }; // straight up
            }
            else {
                reverse_dir = { -entry_dir.x, -entry_dir.y, -entry_dir.z };
            }
        }
        else {
            // no meaningful entry velocity -> straight up fallback
            reverse_dir = { 0.f, 0.f, 1.f };
        }

        float rev_speed = entry_speed;
        if (rev_speed < 600.f)
            rev_speed = 600.f;
        if (rev_speed > 3500.f)
            rev_speed = 3500.f;

        move->m_vecVelocity = vec_mul(reverse_dir, rev_speed);

        // client: undo PostTeleportationCameraFixup by restoring engine view angles
        if (portal::engine_client) {
            portal::engine_client->set_view_angles(g_pre.view_angles);
        }
    }

    g_pre.valid = false;
}

} // namespace hack::features::misc::reportal
