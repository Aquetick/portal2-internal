#pragma once
#include "sdk/misc/color_t.hpp"
#include <vcruntime.h>

namespace opts {
    struct chams_opts_t {
    public:
        bool m_enabled = false;
        int m_material = 0;
        color_t m_color = {255, 255, 255};
    };

    struct portal_colors_t {
    public:
        color_t m_portal_1 = {255, 255, 100, 255};
        color_t m_portal_2 = {100, 255, 255, 255};

    public:
        enum e_identifier : std::size_t {
            PORTAL_1 = 0,
            PORTAL_2,
            PORTAL_MAX,

            PLAYER_1 = 0,
            PLAYER_2,
            PLAYER_MAX
        };

        color_t& operator[](size_t index) {
            return at(index);
        }

        color_t& at(size_t index) {
            switch (index) {
            case PORTAL_1:
                return m_portal_1;
            default:
                return m_portal_2;
            }
        }
    };

    inline bool bhop = false;
    inline bool autostrafer = false;
    inline bool airacceleration_fix = false;
    inline float airacceleration_value = 5.f;
    inline float fov_value = 90.f;

    // menu accent color (NeverLuck)
    inline constinit color_t menu_accent = {75, 126, 255, 255};

    inline bool portal_any_surface = false;
    inline bool portal_any_surface_hold = true;
    inline int portal_any_surface_key = 0x58; // X

    inline bool speedometer = false;
    inline bool jump_stats = false;
    inline int quicksave_key = 0x75; // F6
    inline int quickload_key = 0x76; // F7
    inline bool edgejump = false;
    inline bool edgejump_hold = true;
    inline int edgejump_key = 0x56; // V
    inline bool fullbright = false;
    inline bool nofog = false;
    inline bool button_glitch = false;
    // air dash — dash in view direction on key press (single tap, not hold)
    inline bool air_dash_enabled = false;
    inline int air_dash_key = 0x42; // B
    inline float air_dash_impulse = 600.f; // dash speed in units/s
    inline int air_dash_cooldown_ticks = 10; // cooldown in ticks (0 = no cooldown)

    // forward boost — horizontal impulse in camera view direction (R), pitch ignored
    inline bool forward_boost_enabled = false;
    inline int forward_boost_key = 0x52; // R
    inline float forward_boost_impulse = 500.f; // units/s
    inline int forward_boost_cooldown_ticks = 10; // cooldown in ticks (0 = no cooldown)

    // backward boost — horizontal impulse opposite to camera view direction (Z), pitch ignored
    inline bool backward_boost_enabled = false;
    inline int backward_boost_key = 0x5A; // Z
    inline float backward_boost_impulse = 500.f; // units/s
    inline int backward_boost_cooldown_ticks = 10; // cooldown in ticks (0 = no cooldown)

    inline bool custom_zoom = false;
    inline int custom_zoom_key = 0x04; // middle mouse (mouse wheel click)
    inline float custom_zoom_fov = 30.f; // target FOV while zoomed
    inline float custom_zoom_sens = 0.5f; // mouse sensitivity multiplier while zoomed
    inline bool mat_ambient_light_enabled = false;
    inline constinit color_t mat_ambient_light_value = {0, 0, 0};

    // reportal (portal speed boost) — gated by reportal_enabled
    inline bool reportal_enabled = false;
    inline int reportal_boost_key = 0x43; // C
    inline int reportal_flat_mode = 0; // 0 = Flat (units), 1 = Multiplier
    inline float reportal_flat_boost = 300.f; // units added to exit speed
    inline float reportal_multiplier = 2.f; // ×2..×8 of current speed
    inline bool reportal_reverse_enabled = false;
    inline int reportal_reverse_key = 0x56; // V

    inline bool trails = false;
    inline constinit color_t trails_color = {255, 100, 255};
    inline float trails_life_time = 1.f;

    inline constinit portal_colors_t portal_colors[2];

    inline constinit chams_opts_t portal_gun_chams;
    inline constinit chams_opts_t chell_chams;
    inline constinit chams_opts_t wheatley_chams;
} // namespace opts
