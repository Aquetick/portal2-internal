#include "hack/hooks/hooks.hpp"
#include "imgui_impl_dx9.h"
#include "imgui_impl_win32.h"
#include "hack/features/features.hpp"
#include "hack/features/misc/misc.hpp"

#include <string>

namespace hack::hooks::hooked {
    namespace {
        constexpr std::uint32_t kColorWriteDefaultValue = -1;
        constexpr std::uint32_t kSrgbWriteDefaultValue = 0;

        // @note: @es3n1n: we should overwrite D3DRS_COLORWRITEENABLE/D3DRS_SRGBWRITEENABLE
        // in order to disable source engine color correction
        struct scoped_color_correction_disabler_t {
        public:
            constexpr scoped_color_correction_disabler_t() = default;

            inline scoped_color_correction_disabler_t(IDirect3DDevice9* device): _device(device), _color_write_value(0u), _srgb_write_value(0u) {
                backup();
                apply();
            }

            inline ~scoped_color_correction_disabler_t() {
                restore();
            }
        public:
            __forceinline void backup() {
                _device->GetRenderState(D3DRS_COLORWRITEENABLE, &_color_write_value);
                _device->GetRenderState(D3DRS_SRGBWRITEENABLE, &_srgb_write_value);
            }

            __forceinline void apply() {
                _device->SetRenderState(D3DRS_COLORWRITEENABLE, kColorWriteDefaultValue);
                _device->SetRenderState(D3DRS_SRGBWRITEENABLE, kSrgbWriteDefaultValue);
            }

            __forceinline void restore() {
                _device->SetRenderState(D3DRS_COLORWRITEENABLE, _color_write_value);
                _device->SetRenderState(D3DRS_SRGBWRITEENABLE, _srgb_write_value);
            }
        private:
            IDirect3DDevice9* _device = nullptr;
            DWORD _color_write_value = 0u, _srgb_write_value = 0u;
        };
    } // namespace

    namespace {
        bool imgui_ready = false;

        bool ensure_init(IDirect3DDevice9* device) {
            if (imgui_ready)
                return true;

            if (!device)
                return false;

            // The Present hook can fire before the game window is known. Do not
            // initialize ImGui with a null HWND: that silently breaks mouse
            // input and leaves DisplaySize at (0,0), so the menu never shows.
            // Prefer the device's focus window: util::input::win may still point
            // at whatever window was foreground when the DLL was injected.
            HWND hwnd = nullptr;
            D3DDEVICE_CREATION_PARAMETERS creation_parameters{};
            if (SUCCEEDED(device->GetCreationParameters(&creation_parameters)))
                hwnd = creation_parameters.hFocusWindow;

            if (!hwnd || !IsWindow(hwnd))
                hwnd = util::input::win;

            if (!hwnd || !IsWindow(hwnd))
                hwnd = FindWindowA("Valve001", nullptr);

            if (!hwnd || !IsWindow(hwnd))
                return false;

            util::input::init(hwnd);

            ImGui::CreateContext();
            menu::setup();

            if (!ImGui_ImplWin32_Init(hwnd) || !ImGui_ImplDX9_Init(device)) {
                ImGui::DestroyContext();
                return false;
            }

            imgui_ready = true;
            return true;
        }

        __forceinline void draw(IDirect3DDevice9* device) {
            scoped_color_correction_disabler_t color_correction_fix(device);

            ImGui_ImplDX9_NewFrame();
            ImGui_ImplWin32_NewFrame();

            ImGui::NewFrame();

            cfg::apply_rainbow();
            features::present();

            // on-screen debug overlay for button glitch (red text, top-left)
            const auto& dbg_lines = features::misc::button_glitch_debug_lines();
            if (!dbg_lines.empty()) {
                auto* draw_list = ImGui::GetForegroundDrawList();
                ImVec2 pos(10.f, 10.f);
                for (const auto& line : dbg_lines) {
                    draw_list->AddText(ImVec2(pos.x, pos.y), IM_COL32(255, 0, 0, 255), line.c_str());
                    pos.y += 16.f;
                }
            }

            menu::render();

            ImGui::EndFrame();
            ImGui::Render();
            ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
        }
    } // namespace

    long __stdcall present(IDirect3DDevice9* device, RECT* src_rect, RECT* dest_rect, HWND dest_wnd_override, RGNDATA* dirty_region) {
        static auto o = vmt::dx9.original<decltype(&present)>(17);

        if (ensure_init(device))
            draw(device);

        return o(device, src_rect, dest_rect, dest_wnd_override, dirty_region);
    }
} // namespace hack::hooks::hooked
