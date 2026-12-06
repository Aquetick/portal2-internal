#include "hooks.hpp"
#include "hack/features/features.hpp"

namespace hack::hooks::hooked {
    void __stdcall process_movement_server(void* player, c_move_data* move) {
        static auto o = vmt::game_movement_server.original<void(__thiscall*)(void*, void*, c_move_data*)>(1);
        features::misc::reportal::begin(move);
        o(portal::game_movement_server, player, move);
        features::misc::reportal::apply(move);
        // button_glitch_server::apply(move); — disabled due to game crash on StartTouch call
        // noclip_ground(move); — replaced by air_dash (create-move based)
        features::misc::air_dash_apply(move);
        features::misc::forward_boost_apply(move);
        features::misc::backward_boost_apply(move);
    }

    void __stdcall process_movement_client(void* player, c_move_data* move) {
        static auto o = vmt::game_movement_client.original<void(__thiscall*)(void*, void*, c_move_data*)>(1);
        features::misc::reportal::begin(move);
        o(portal::game_movement_client, player, move);
        features::misc::reportal::apply(move);
    }
} // namespace hack::hooks::hooked

namespace hack::hooks {
    namespace detours {
        void setup() { }
        void unhook() { }
    } // namespace detours

    namespace vmt {
        void setup() {
            TRACE_FN;

            hl_client.setup(portal::hl_client);
            hl_client.hook(21, hooked::create_move);

            dx9.setup(portal::dx9);
            dx9.hook(16, hooked::reset);
            dx9.hook(17, hooked::present);

            clientmode.setup(portal::clientmode);
            clientmode.hook(18, hooked::override_view);

            model_render.setup(portal::model_render);
            model_render.hook(19, hooked::draw_model_execute);

            // Reportal: GameMovement001::ProcessMovement at vtable index 1
            if (portal::game_movement_server) {
                game_movement_server.setup(portal::game_movement_server);
                game_movement_server.hook(1, hooked::process_movement_server);
            }
            if (portal::game_movement_client) {
                game_movement_client.setup(portal::game_movement_client);
                game_movement_client.hook(1, hooked::process_movement_client);
            }
        }

        void unhook() {
            TRACE_FN;

            hl_client.unhook();
            dx9.unhook();
            clientmode.unhook();
            model_render.unhook();
            game_movement_server.unhook();
            game_movement_client.unhook();
        }
    } // namespace vmt

    void setup() {
        TRACE_FN;

        detours::setup();
        vmt::setup();
    }

    void unhook() {
        TRACE_FN;

        detours::unhook();
        vmt::unhook();
    }
} // namespace hack::hooks
