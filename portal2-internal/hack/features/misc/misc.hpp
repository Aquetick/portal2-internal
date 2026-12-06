#pragma once
#include "sdk/portal.hpp"
#include "sdk/structs/c_move_data.hpp"
#include <optional>
#include <string>
#include <vector>
#include <Windows.h>

namespace hack::features::misc {
    // callbacks
    //
    void airacceleration_fix();
    void apply_acceleration(const std::optional<float>& new_value = std::nullopt);

    // create-move
    //
    // create-move
    //
    void bhop(c_usercmd* cmd);
    void autostrafer(c_usercmd* cmd);
    void portal_any_surface();
    void edge_jump(c_usercmd* cmd);
    void jump_tracker(c_usercmd* cmd);
    // air dash — dash in view direction on key press (create-move)
    void air_dash(c_usercmd* cmd);
    void air_dash_apply(c_move_data* move);
    // directional boost — horizontal impulse in/opposite to view direction (create-move)
    void forward_boost(c_usercmd* cmd);
    void backward_boost(c_usercmd* cmd);
    void forward_boost_apply(c_move_data* move);
    void backward_boost_apply(c_move_data* move);
    // returns true when movement bindings (B/R/Z) should be allowed to fire
    inline bool can_use_movement_bindings() {
        if (!portal::engine_client || !portal::cvar)
            return false;

        // game window must be in foreground
        HWND foreground = GetForegroundWindow();
        if (!foreground)
            return false;

        static HWND game_window = FindWindowA("Valve001", nullptr);
        if (game_window && foreground != game_window)
            return false;

        // console must not be visible: check con_visible cvar
        if (auto* con_visible = portal::cvar->find_convar("con_visible")) {
            if (con_visible->m_int_value > 0 || con_visible->m_float_value > 0.f)
                return false;
        }

        // console / chat must not be visible: try IsConsoleVisible via vtable (indices vary by build)
        using is_console_visible_t = bool(__thiscall*)(void*);
        for (int idx : {91, 94, 95, 96}) {
            auto fn = util::mem::virtual_function<is_console_visible_t>(portal::engine_client, idx);
            if (fn) {
                __try {
                    if (fn(portal::engine_client))
                        return false;
                } __except (EXCEPTION_EXECUTE_HANDLER) {
                }
            }
        }

        return true;
    }
    // expose zoom state as accessor (defined in customzoom.cpp)
    void custom_zoom();
    bool custom_zoom_zoomed();
    void quick_points();
    void render_tweaks();

    // reportal (portal speed boost) — applied in ProcessMovement hooks
    namespace reportal {
        void begin(c_move_data* move);
        void apply(c_move_data* move);
    } // namespace reportal

    // present (overlay)
    //
    void speedometer_overlay();

    // last-jump state (tracker writes, overlay reads)
    //
    namespace jump {
        inline bool has_takeoff = false;
        inline vec3_t takeoff_pos{};
        inline float takeoff_speed = 0.f;
        inline float last_distance = 0.f;
        inline float last_speed = 0.f;
        inline bool has_result = false;
    } // namespace jump

    // button glitch state (removed feature, kept for speedometer overlay debug)
    //
    namespace button {
        inline bool touching = false;
        inline int touch_ticks = 0;
        inline int last_touch_ticks = 0;
        inline bool has_last_touch = false;
    } // namespace button

    inline void create_move(c_usercmd* cmd) {
        autostrafer(cmd);
        bhop(cmd);
        portal_any_surface();
        edge_jump(cmd);
        jump_tracker(cmd);
        air_dash(cmd);
        forward_boost(cmd);
        backward_boost(cmd);
        custom_zoom();
        quick_points();
        render_tweaks();
    }

    inline void present() {
        speedometer_overlay();
    }
} // namespace hack::features::misc