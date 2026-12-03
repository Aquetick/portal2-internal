#include "misc.hpp"

#include "hack/cfg/opts.hpp"
#include <cctype>
#include <cstdio>
#include <cstdarg>
#include <cmath>
#include <fstream>
#include <string>
#include <vector>
#include <direct.h>

namespace hack::features::misc {
    namespace {
        // file-based debug log
        inline const char* k_debug_log_dir = "D:\\Button_debug";
        inline const char* k_debug_log_path = "D:\\Button_debug\\button_glitch_debug.log";

        void ensure_debug_dir() {
            _mkdir(k_debug_log_dir);
        }

        void dbg_log(const char* msg) {
            ensure_debug_dir();
            std::ofstream f(k_debug_log_path, std::ios::app);
            if (f.is_open()) {
                f << msg << "\n";
                f.close();
            }
        }

        void dbg_logf(const char* fmt, ...) {
            char buf[256];
            va_list args;
            va_start(args, fmt);
            std::vsnprintf(buf, sizeof(buf), fmt, args);
            va_end(args);
            dbg_log(buf);
        }

        // on-screen debug text
        inline std::vector<std::string> g_debug_lines;
        inline void dbg_screen(const char* msg) {
            g_debug_lines.push_back(msg);
            if (g_debug_lines.size() > 8)
                g_debug_lines.erase(g_debug_lines.begin());
        }
        inline void dbg_screenf(const char* fmt, ...) {
            char buf[256];
            va_list args;
            va_start(args, fmt);
            std::vsnprintf(buf, sizeof(buf), fmt, args);
            va_end(args);
            dbg_screen(buf);
        }

        // find any entity under the player's feet within k_scan_radius units.
        // No class name filtering - class name reading is unreliable on server side.
        // Returns the first non-player entity found nearby.
        bool entity_under_feet(c_entitylist* entlist, c_base_player* local, c_base_entity** out_entity = nullptr) {
            if (!entlist || !local)
                return false;

            const vec3_t feet = local->m_vecOrigin();
            const int flags = local->m_fFlags();
            const bool onground = (flags & e_ent_flags::fl_onground) != 0;

            char pl_dbg[200];
            std::snprintf(pl_dbg, sizeof(pl_dbg), "button_glitch: player origin=%.1f %.1f %.1f flags=%i onground=%i",
                feet.x, feet.y, feet.z, flags, onground ? 1 : 0);
            dbg_log(pl_dbg);

            const float k_scan_radius = 40.f; // button footprint size
            const float k_scan_radius_sq = k_scan_radius * k_scan_radius;

            bool found = false;

            __try {
                for (int i = 0; i < 2048; ++i) {
                    c_base_entity* e = entlist->get_client_entity(i);
                    if (!e || e == reinterpret_cast<c_base_entity*>(local))
                        continue;

                    const vec3_t o = e->m_vecOrigin();
                    const float dx = feet.x - o.x;
                    const float dy = feet.y - o.y;
                    const float dz = feet.z - o.z;
                    const float dist2d_sq = dx * dx + dy * dy;
                    if (dist2d_sq > k_scan_radius_sq)
                        continue;
                    if (dz < -8.f || dz > 34.f)
                        continue;

                    char ent_dbg[220];
                    std::snprintf(ent_dbg, sizeof(ent_dbg),
                        "button_glitch: entity idx=%i origin=%.1f %.1f %.1f dist2d=%.1f dz=%.1f",
                        i, o.x, o.y, o.z, std::sqrt(dist2d_sq), dz);
                    dbg_log(ent_dbg);

                    found = true;
                    if (out_entity)
                        *out_entity = e;
                    break;
                }
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                return false;
            }
            return found;
        }
    } // namespace

    // 1-tick button glitch helper (client-side, create_move)
    void button_glitch(c_usercmd* cmd) {
        if (!opts::button_glitch) {
            button::touching = false;
            button::touch_ticks = 0;
            return;
        }

        if (!portal::players::local.get()) {
            button::touching = false;
            button::touch_ticks = 0;
            return;
        }

        auto* local = portal::players::local.operator->();
        if (!local) {
            button::touching = false;
            button::touch_ticks = 0;
            return;
        }

        bool armed = true;
        if (opts::button_glitch_hold) {
            const int key = opts::button_glitch_key;
            armed = (key > 0 && key < 256) && util::input::get(key).m_state != util::input::e_button_state::idle;
        }

        const bool onground = (local->m_fFlags() & e_ent_flags::fl_onground) != 0;
        const bool touching = onground && entity_under_feet(portal::entitylist, local);

        if (touching) {
            button::touching = true;
            ++button::touch_ticks;
        } else {
            if (button::touching && button::touch_ticks > 0) {
                button::last_touch_ticks = button::touch_ticks;
                button::has_last_touch = true;
            }
            button::touching = false;
            button::touch_ticks = 0;
        }

        // NOTE: client-side no longer forces in_jump - server-side StartTouch
        // handles making the button sticky. This prevents unwanted jumping.
    }

    // accessor for on-screen debug text (used by present overlay)
    const std::vector<std::string>& button_glitch_debug_lines() {
        return g_debug_lines;
    }

    // -----------------------------------------------------------------------
    // SERVER-SIDE button glitch (runs inside ProcessMovement on server.dll)
    // -----------------------------------------------------------------------
    namespace button_glitch_server {
        inline bool toggle_active = false;
        inline bool toggle_prev_down = false;
        inline bool last_touching = false;

        void apply(c_move_data* move) {
            if (!opts::button_glitch || !move) {
                dbg_log("button_glitch: disabled or null move");
                dbg_screen("button_glitch: disabled or null move");
                return;
            }

            if (!portal::engine_client || !portal::global_vars) {
                dbg_log("button_glitch: no engine_client or global_vars");
                dbg_screen("button_glitch: no engine_client or global_vars");
                return;
            }
            int local_idx = portal::engine_client->get_local_player();
            if (move->player_index() != local_idx) {
                char dbg[128];
                std::snprintf(dbg, sizeof(dbg), "button_glitch: skip player=%i local=%i",
                    move->player_index(), local_idx);
                dbg_log(dbg);
                return;
            }

            if (!portal::entitylist) {
                dbg_log("button_glitch: entitylist is null!");
                dbg_screen("button_glitch: entitylist is null!");
                return;
            }

            // get the player entity from entitylist (works on host/server)
            c_base_entity* server_local = portal::entitylist->get_client_entity(local_idx);
            if (!server_local) {
                dbg_log("button_glitch: server_local is null!");
                dbg_screen("button_glitch: server_local is null!");
                return;
            }

            // --- toggle mode: press once -> active until pressed again ---
            bool armed = true;
            if (opts::button_glitch_toggle) {
                const int key = opts::button_glitch_key;
                bool key_down = (key > 0 && key < 256) &&
                                util::input::get(key).m_state != util::input::e_button_state::idle;

                if (key_down && !toggle_prev_down)
                    toggle_active = !toggle_active;

                toggle_prev_down = key_down;
                armed = toggle_active;
            }
            else {
                // hold mode: only while bind is held
                const int key = opts::button_glitch_key;
                armed = (key > 0 && key < 256) &&
                        util::input::get(key).m_state != util::input::e_button_state::idle;
            }

            // persistent sticky button entity - remains set until bind released/toggle off
            static c_base_entity* sticky_button = nullptr;
            // try different vtable indices for StartTouch (20-24)
            static int start_touch_index = 22;
            static int start_touch_tried[5] = { 20, 21, 22, 23, 24 };
            static int start_touch_idx_pos = 0;

            if (!armed) {
                // not armed - clear sticky button so it stops being touched
                if (sticky_button) {
                    dbg_log("button_glitch: bind released, clearing sticky button");
                    dbg_screen("button_glitch: sticky cleared");
                }
                sticky_button = nullptr;
                last_touching = false;
                return;
            }

            dbg_log("button_glitch: armed, scanning for entity under feet");
            dbg_screen("button_glitch: armed, scanning for entity under feet");

            // detect any entity under feet (within 40 units)
            c_base_entity* ent = nullptr;
            bool touching = false;
            __try {
                touching = entity_under_feet(portal::entitylist, reinterpret_cast<c_base_player*>(server_local), &ent);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                touching = false;
                ent = nullptr;
            }

            char dbg[160];
            std::snprintf(dbg, sizeof(dbg), "button_glitch: touching=%i ent=%p", touching ? 1 : 0, ent);
            dbg_log(dbg);
            dbg_screen(dbg);

            // rising edge: player just stepped onto something while glitch armed -> remember it as sticky
            if (touching && ent && !last_touching) {
                sticky_button = ent;
                dbg_logf("button_glitch: rising edge, sticky_button set to %p", sticky_button);
                dbg_screen("button_glitch: sticky set");
            }

            last_touching = touching;

            // call StartTouch on sticky_button every tick while armed
            // try different vtable indices until one works without SEH exception
            if (sticky_button) {
                // safety: don't call StartTouch on the player itself
                if (sticky_button == reinterpret_cast<c_base_entity*>(server_local)) {
                    sticky_button = nullptr;
                    dbg_log("button_glitch: sticky_button is player, cleared");
                    dbg_screen("button_glitch: sticky cleared");
                }
                // safety: if player moved too far from sticky_button, clear it
                else {
                    const vec3_t feet = server_local->m_vecOrigin();
                    const vec3_t sticky_origin = sticky_button->m_vecOrigin();
                    const float dx = feet.x - sticky_origin.x;
                    const float dy = feet.y - sticky_origin.y;
                    const float dz = feet.z - sticky_origin.z;
                    const float dist2d = std::sqrt(dx * dx + dy * dy);
                    if (dist2d > 200.f) {
                        sticky_button = nullptr;
                        dbg_logf("button_glitch: sticky_button too far (%.1f), cleared", dist2d);
                        dbg_screen("button_glitch: sticky cleared");
                    }
                }

                if (sticky_button) {
                    int idx = start_touch_tried[start_touch_idx_pos];
                    __try {
                        using fn_t = void(__thiscall*)(void*, void*);
                        auto fn = util::mem::virtual_function<fn_t>(sticky_button, idx);
                        if (fn) {
                            fn(sticky_button, reinterpret_cast<void*>(server_local));
                            dbg_logf("button_glitch: StartTouch FIRED on sticky %p using vtable index %i", sticky_button, idx);
                            dbg_screenf("button_glitch: StartTouch index=%i OK", idx);
                            // found working index, stick with it
                            start_touch_index = idx;
                        } else {
                            dbg_logf("button_glitch: StartTouch fn is null at index %i", idx);
                            // try next index on next tick
                            start_touch_idx_pos = (start_touch_idx_pos + 1) % 5;
                        }
                    } __except (EXCEPTION_EXECUTE_HANDLER) {
                        dbg_logf("button_glitch: StartTouch SEH exception at index %i on sticky %p", idx, sticky_button);
                        // try next index on next tick
                        start_touch_idx_pos = (start_touch_idx_pos + 1) % 5;
                    }
                }
            }
        }
    } // namespace button_glitch_server
} // namespace hack::features::misc
