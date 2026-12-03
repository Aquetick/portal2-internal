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
        // case-insensitive substring match on the client class name,
        // so both prop_floor_button and prop_under_button (and any
        // future button class) are picked up without hardcoding names.
        bool class_has(c_clientclass* cc, const char* sub) {
            if (!cc || !cc->m_network_name)
                return false;
            for (const char* n = cc->m_network_name; *n; ++n) {
                const char* a = n;
                const char* b = sub;
                while (*a && *b && std::tolower(static_cast<unsigned char>(*a)) == *b) {
                    ++a;
                    ++b;
                }
                if (!*b)
                    return true;
            }
            return false;
        }

        // forward declarations (dbg_log defined below after feet_on_button)
        void dbg_log(const char* msg);
        void dbg_logf(const char* fmt, ...);

        // geometric touch check: feet within the button plate footprint.
        // Also logs all buttons found with their coords/classes for debugging.
        bool feet_on_button(c_entitylist* entlist, c_base_player* local, c_base_entity** out_button = nullptr) {
            if (!entlist || !local)
                return false;

            const vec3_t feet = local->m_vecOrigin();
            const int flags = local->m_fFlags();
            const bool onground = (flags & e_ent_flags::fl_onground) != 0;

            // log player state once per call when armed
            char pl_dbg[200];
            std::snprintf(pl_dbg, sizeof(pl_dbg), "button_glitch: player origin=%.1f %.1f %.1f flags=%i onground=%i",
                feet.x, feet.y, feet.z, flags, onground ? 1 : 0);
            dbg_log(pl_dbg);

            static bool logged_all_classes = false;
            if (!logged_all_classes) {
                logged_all_classes = true;
                for (int i = 0; i < 2048; ++i) {
                    c_base_entity* e = entlist->get_client_entity(i);
                    if (!e)
                        continue;
                    c_clientclass* cc = e->get_client_class();
                    const char* classname = cc && cc->m_network_name ? cc->m_network_name : "?";
                    char cls_dbg[160];
                    std::snprintf(cls_dbg, sizeof(cls_dbg), "button_glitch: entity idx=%i class=%s", i, classname);
                    dbg_log(cls_dbg);
                }
            }

            bool found = false;

            __try {
                for (int i = 0; i < 2048; ++i) {
                    c_base_entity* e = entlist->get_client_entity(i);
                    if (!e || e == reinterpret_cast<c_base_entity*>(local))
                        continue;
                    c_clientclass* cc = e->get_client_class();
                    const char* classname = cc && cc->m_network_name ? cc->m_network_name : "?";

                    // log any entity with "button" in class name, regardless of distance
                    if (class_has(cc, "button")) {
                        const vec3_t o = e->m_vecOrigin();
                        const float dx = feet.x - o.x;
                        const float dy = feet.y - o.y;
                        const float dz = feet.z - o.z;
                        const float dist2d = std::sqrt(dx * dx + dy * dy);
                        char btn_dbg[220];
                        std::snprintf(btn_dbg, sizeof(btn_dbg),
                            "button_glitch: button idx=%i class=%s origin=%.1f %.1f %.1f dist2d=%.1f dz=%.1f",
                            i, classname, o.x, o.y, o.z, dist2d, dz);
                        dbg_log(btn_dbg);
                    }

                    if (!class_has(e->get_client_class(), "button"))
                        continue;

                    const vec3_t o = e->m_vecOrigin();
                    const float dx = feet.x - o.x;
                    const float dy = feet.y - o.y;
                    const float dz = feet.z - o.z;
                    if (dx * dx + dy * dy > 40.f * 40.f)
                        continue;
                    if (dz < -8.f || dz > 34.f)
                        continue;
                    found = true;
                    if (out_button)
                        *out_button = e;
                    break;
                }
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                return false;
            }
            return found;
        }

        // file-based debug log - appends to a file so we can read it after testing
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

        // on-screen debug text (drawn in Present overlay)
        inline std::vector<std::string> g_debug_lines;
        inline void dbg_screen(const char* msg) {
            g_debug_lines.push_back(msg);
            if (g_debug_lines.size() > 8)
                g_debug_lines.erase(g_debug_lines.begin());
        }
    } // namespace

    // 1-tick button glitch helper.
    // While the bind is held, counts ticks spent touching a floor/under
    // button (HUD shows the live counter) and auto step-offs (jump) after
    // N ticks, so the server only ever sees a short touch - the exact
    // condition the sticky-button glitch needs. Pure client input, the
    // same primitive as bhop/edge jump, no sv_cheats involved.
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
        const bool touching = onground && feet_on_button(portal::entitylist, local);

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

        int n = opts::button_touch_ticks;
        if (n < 1)
            n = 1;
        else if (n > 5)
            n = 5;

        if (armed && touching && button::touch_ticks >= n)
            cmd->m_buttons |= e_cmd_buttons::in_jump;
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
        inline c_base_entity* last_button = nullptr;
        inline bool last_touching = false;

        void apply(c_move_data* move) {
            if (!opts::button_glitch || !move) {
                dbg_log("button_glitch: disabled or null move");
                dbg_screen("button_glitch: disabled or null move");
                return;
            }

            // only the local player's move data is authoritative on server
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

            // get the server-side player entity (on host, client entitylist sees server entities too)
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

            if (!armed) {
                dbg_log("button_glitch: not armed");
                return;
            }

            dbg_log("button_glitch: armed, scanning for button");
            dbg_screen("button_glitch: armed, scanning for button");

            // detect button under feet (use client entitylist - sees server entities on host)
            c_base_entity* btn = nullptr;
            bool touching = false;
            __try {
                touching = feet_on_button(portal::entitylist, reinterpret_cast<c_base_player*>(server_local), &btn);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                touching = false;
                btn = nullptr;
            }

            char dbg[160];
            std::snprintf(dbg, sizeof(dbg), "button_glitch: touching=%i btn=%p", touching ? 1 : 0, btn);
            dbg_log(dbg);
            dbg_screen(dbg);

            // rising edge: player just stepped onto the button while glitch armed
            if (touching && btn && !last_touching) {
                dbg_log("button_glitch: rising edge, calling StartTouch");
                dbg_screen("button_glitch: rising edge, calling StartTouch");
                __try {
                    // CBaseEntity::StartTouch(CBaseEntity *pOther)
                    // guard by SEH: wrong vtable index only means "no stick this time"
                    using fn_t = void(__thiscall*)(void*, void*);
                    auto fn = util::mem::virtual_function<fn_t>(btn, 22);
                    if (fn) {
                        fn(btn, reinterpret_cast<void*>(server_local));
                        dbg_log("button_glitch: StartTouch FIRED");
                        dbg_screen("button_glitch: StartTouch FIRED");
                    } else {
                        dbg_log("button_glitch: StartTouch fn is null (bad vtable index?)");
                        dbg_screen("button_glitch: StartTouch fn is null");
                    }
                } __except (EXCEPTION_EXECUTE_HANDLER) {
                    dbg_log("button_glitch: StartTouch SEH exception");
                    dbg_screen("button_glitch: StartTouch SEH exception");
                }
            }

            last_button = btn;
            last_touching = touching;

            // if we stepped off, clear cache
            if (!touching)
                last_button = nullptr;
        }
    } // namespace button_glitch_server
} // namespace hack::features::misc
