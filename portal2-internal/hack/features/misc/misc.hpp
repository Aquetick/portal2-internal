#pragma once
#include "sdk/portal.hpp"
#include "sdk/structs/c_move_data.hpp"
#include <optional>
#include <string>
#include <vector>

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
    void button_glitch(c_usercmd* cmd);
    // server-side button glitch (runs inside ProcessMovement on server.dll)
    namespace button_glitch_server {
        void apply(c_move_data* move);
    } // namespace button_glitch_server

    // accessor for button glitch on-screen debug lines (used by present overlay)
    inline const std::vector<std::string>& button_glitch_debug_lines();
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

    // button glitch helper state (detector writes, overlay reads)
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
        button_glitch(cmd);
        custom_zoom();
        quick_points();
        render_tweaks();
    }

    inline void present() {
        speedometer_overlay();
    }
} // namespace hack::features::misc