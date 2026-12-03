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
    inline bool button_glitch_hold = true;
    inline int button_glitch_key = 0x42; // B
    inline bool button_glitch_toggle = false; // toggle mode: press once, buttons stay active
    inline int button_touch_ticks = 1; // auto step off after N ticks touching (1..5)

    // noclip_ground (noclip without flying) — gated by noclip_ground_enabled
    inline bool noclip_ground_enabled = false;
    inline int noclip_ground_key = 0x42; // B
    inline bool noclip_ground_hold = true; // hold to use
    inline bool noclip_ground_toggle = false; // toggle mode
    inline float noclip_ground_jump_impulse = 200.f; // forward impulse on activation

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
