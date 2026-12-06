#include "misc.hpp"

#include "hack/cfg/opts.hpp"
#include "../../menu/menu.hpp"
#include "sdk/interfaces/c_engine_client.hpp"
#include "sdk/structs/c_move_data.hpp"
#include "sdk/portal.hpp"
#include "util/input/input.hpp"
#include <cmath>
#include <Windows.h>

namespace hack::features::misc {

// forward boost state
namespace forward_boost_state {
    inline bool pending = false;
    inline vec3_t direction{ 0.f, 0.f, 0.f };
    inline float impulse = 0.f;
    inline int cooldown_ticks_left = 0;
    inline bool prev_key_down = false;
} // namespace forward_boost_state

// backward boost state
namespace backward_boost_state {
    inline bool pending = false;
    inline vec3_t direction{ 0.f, 0.f, 0.f };
    inline float impulse = 0.f;
    inline int cooldown_ticks_left = 0;
    inline bool prev_key_down = false;
} // namespace backward_boost_state

// horizontal forward vector from yaw only (pitch ignored)
static inline void angle_forward_horizontal(float yaw_deg, vec3_t& forward) {
    const float deg2rad = 3.14159265358979323846f / 180.f;
    float yaw = yaw_deg * deg2rad;
    float sy = std::sin(yaw), cy = std::cos(yaw);
    forward.x = cy;
    forward.y = sy;
    forward.z = 0.f;
}

static inline vec3_t vec_mul(const vec3_t& v, float s) {
    return { v.x * s, v.y * s, v.z * s };
}

// forward boost create-move: detect R key press, store horizontal forward intent
void forward_boost(c_usercmd* cmd) {
    if (!opts::forward_boost_enabled)
        return;

        if (!can_use_movement_bindings())
            return;

        const int key = opts::forward_boost_key;
        if (key < 1 || key > 255)
            return;

    bool key_down = util::input::get(key).m_state != util::input::e_button_state::idle;

    if (forward_boost_state::cooldown_ticks_left > 0) {
        forward_boost_state::cooldown_ticks_left--;
    }

    bool just_pressed = key_down && !forward_boost_state::prev_key_down;
    forward_boost_state::prev_key_down = key_down;

    if (!just_pressed || forward_boost_state::cooldown_ticks_left > 0)
        return;

    vec3_t fwd;
    angle_forward_horizontal(cmd->m_viewangles.y, fwd);

    forward_boost_state::direction = fwd;
    forward_boost_state::impulse = opts::forward_boost_impulse;
    forward_boost_state::pending = true;
    forward_boost_state::cooldown_ticks_left = opts::forward_boost_cooldown_ticks;
}

// backward boost create-move: detect Z key press, store horizontal backward intent
void backward_boost(c_usercmd* cmd) {
    if (!opts::backward_boost_enabled)
        return;

        if (!can_use_movement_bindings())
            return;

        const int key = opts::backward_boost_key;
    if (key < 1 || key > 255)
        return;

    bool key_down = util::input::get(key).m_state != util::input::e_button_state::idle;

    if (backward_boost_state::cooldown_ticks_left > 0) {
        backward_boost_state::cooldown_ticks_left--;
    }

    bool just_pressed = key_down && !backward_boost_state::prev_key_down;
    backward_boost_state::prev_key_down = key_down;

    if (!just_pressed || backward_boost_state::cooldown_ticks_left > 0)
        return;

    vec3_t fwd;
    angle_forward_horizontal(cmd->m_viewangles.y, fwd);

    // invert direction for backward boost
    backward_boost_state::direction = { -fwd.x, -fwd.y, 0.f };
    backward_boost_state::impulse = opts::backward_boost_impulse;
    backward_boost_state::pending = true;
    backward_boost_state::cooldown_ticks_left = opts::backward_boost_cooldown_ticks;
}

// forward boost apply: add horizontal impulse to velocity in ProcessMovement
void forward_boost_apply(c_move_data* move) {
    if (!opts::forward_boost_enabled || !move)
        return;

    if (!forward_boost_state::pending)
        return;

    vec3_t impulse_vec = vec_mul(forward_boost_state::direction, forward_boost_state::impulse);
    move->m_vecVelocity.x += impulse_vec.x;
    move->m_vecVelocity.y += impulse_vec.y;
    move->m_vecVelocity.z += impulse_vec.z;

    forward_boost_state::pending = false;
}

// backward boost apply: add horizontal impulse to velocity in ProcessMovement
void backward_boost_apply(c_move_data* move) {
    if (!opts::backward_boost_enabled || !move)
        return;

    if (!backward_boost_state::pending)
        return;

    vec3_t impulse_vec = vec_mul(backward_boost_state::direction, backward_boost_state::impulse);
    move->m_vecVelocity.x += impulse_vec.x;
    move->m_vecVelocity.y += impulse_vec.y;
    move->m_vecVelocity.z += impulse_vec.z;

    backward_boost_state::pending = false;
}

} // namespace hack::features::misc
