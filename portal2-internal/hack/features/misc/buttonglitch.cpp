#include "misc.hpp"

#include "hack/cfg/opts.hpp"
#include <cctype>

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

        // geometric touch check: feet within the button plate footprint.
        // entlist: which entity list to query (client for client-side, server for server-side).
        bool feet_on_button(c_entitylist* entlist, c_base_player* local, c_base_entity** out_button = nullptr) {
            if (!entlist || !local)
                return false;

            const vec3_t feet = local->m_vecOrigin();
            bool found = false;

            __try {
                for (int i = 0; i < 2048; ++i) {
                    c_base_entity* e = entlist->get_client_entity(i);
                    if (!e || e == reinterpret_cast<c_base_entity*>(local))
                        continue;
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
                util::logger::debug("button_glitch_server: disabled or null move");
                return;
            }

            // only the local player's move data is authoritative on server
            if (!portal::engine_client || !portal::global_vars) {
                util::logger::debug("button_glitch_server: no engine_client or global_vars");
                return;
            }
            int local_idx = portal::engine_client->get_local_player();
            if (move->player_index() != local_idx) {
                util::logger::debug("button_glitch_server: player=%i != local=%i, skipping",
                    move->player_index(), local_idx);
                return;
            }

            if (!portal::players::local.get()) {
                util::logger::debug("button_glitch_server: no local player");
                return;
            }

            auto* local = portal::players::local.operator->();
            if (!local) {
                util::logger::debug("button_glitch_server: local player null");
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

            if (!armed)
                return;

            // detect button under feet (use SERVER entity list - client one is wrong on server.dll)
            c_base_entity* btn = nullptr;
            bool touching = false;
            if (portal::server_entitylist) {
                __try {
                    touching = feet_on_button(portal::server_entitylist, local, &btn);
                } __except (EXCEPTION_EXECUTE_HANDLER) {
                    touching = false;
                    btn = nullptr;
                }
                util::logger::debug("button_glitch_server: player=%i armed=%i touching=%i btn=%p",
                    move->player_index(), armed ? 1 : 0, touching ? 1 : 0, btn);
            } else {
                util::logger::warn("button_glitch_server: server_entitylist is null!");
            }

            // rising edge: player just stepped onto the button while glitch armed
            if (touching && btn && !last_touching) {
                __try {
                    // CBaseEntity::StartTouch(CBaseEntity *pOther)
                    // guard by SEH: wrong vtable index only means "no stick this time"
                    using fn_t = void(__thiscall*)(void*, void*);
                    auto fn = util::mem::virtual_function<fn_t>(btn, 22);
                    if (fn) {
                        fn(btn, reinterpret_cast<void*>(local));
                        util::logger::debug("button_glitch: StartTouch fired on button %p", btn);
                    }
                } __except (EXCEPTION_EXECUTE_HANDLER) {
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
