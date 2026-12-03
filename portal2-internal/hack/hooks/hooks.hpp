#pragma once
#include "hack/hack.hpp"
#include "sdk/interfaces/c_clientmode.hpp"
#include "sdk/structs/c_move_data.hpp"
#include <d3d9.h>

namespace hack::hooks {
    namespace hooked {
        void __stdcall create_move(int sequence_number, float input_sample_frametime, bool active);
        long __stdcall present(IDirect3DDevice9* device, RECT* src_rect, RECT* dest_rect, HWND dest_wnd_override, RGNDATA* dirty_region);
        long __stdcall reset(IDirect3DDevice9* pthis, D3DPRESENT_PARAMETERS* params);
        void __stdcall override_view(c_view_setup* setup);
        void __fastcall draw_model_execute(c_model_render* pthis, void* edx, void* context, void* state, model_render_info_t* info, void* matrix);

        // Reportal: IGameMovement::ProcessMovement (vtable index 1)
        void __stdcall process_movement_server(void* player, c_move_data* move);
        void __stdcall process_movement_client(void* player, c_move_data* move);
    } // namespace hooked

    namespace detours {
        void setup();
        void unhook();
    } // namespace detours

    namespace vmt {
        inline util::hooking::vmt hl_client;
        inline util::hooking::vmt dx9;
        inline util::hooking::vmt clientmode;
        inline util::hooking::vmt model_render;
        inline util::hooking::vmt game_movement_server;
        inline util::hooking::vmt game_movement_client;

        void setup();
        void unhook();
    } // namespace vmt

    void setup();
    void unhook();
} // namespace hack::hooks
