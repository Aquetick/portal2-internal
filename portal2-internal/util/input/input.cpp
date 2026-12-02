#include "input.hpp"
#include "hack/hack.hpp"
#include "imgui_impl_win32.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

namespace util::input {
    namespace {
        bool attach(HWND hwnd) {
            if (!hwnd || !IsWindow(hwnd))
                return false;

            if (win == hwnd && _original)
                return true;

            // move the hook if we were attached to an older window
            if (win && _original && IsWindow(win))
                SetWindowLongW(win, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(_original));

            win = hwnd;
            _original = reinterpret_cast<WNDPROC>(SetWindowLongW(win, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(wndproc)));
            return _original != nullptr;
        }
    } // namespace

    void init(HWND hwnd) {
        attach(hwnd);
    }

    void init() {
        HWND hwnd = nullptr;

        // the game window can appear a moment after injection; wait for it
        // instead of hooking a null HWND and losing all input
        for (int attempt = 0; attempt < 500 && !hwnd; ++attempt) {
            if (portal::dx9) {
                auto creation_parameters = D3DDEVICE_CREATION_PARAMETERS();
                if (SUCCEEDED(portal::dx9->GetCreationParameters(&creation_parameters)) && creation_parameters.hFocusWindow &&
                    IsWindow(creation_parameters.hFocusWindow))
                    hwnd = creation_parameters.hFocusWindow;
            }

            if (!hwnd)
                hwnd = FindWindowA("Valve001", nullptr);

            if (!hwnd)
                Sleep(10);
        }

        if (!hwnd)
            hwnd = GetForegroundWindow();

        attach(hwnd);
    }

    void deinit() {
        if (win && _original && IsWindow(win))
            SetWindowLongW(win, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(_original));

        win = nullptr;
        _original = nullptr;
    }

    unsigned long __stdcall wndproc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
        for (auto i = 0; i < 256; i++) {
            auto& key = m_keys[i];

            if (key.m_state != e_button_state::pressed)
                continue;

            key.m_state = e_button_state::held;
        }

        // keep a real arrow cursor over the game while the menu is open; the
        // engine otherwise hides it as part of its mouse-capture handling
        if (hack::menu::opened && msg == WM_SETCURSOR && LOWORD(lparam) == HTCLIENT) {
            SetCursor(LoadCursorW(nullptr, IDC_ARROW));
            return TRUE;
        }

        // @todo: @es3n1n: recode this mess and wrap it into macros
        //
        switch (msg) {
            /// "Normal" keys
        case WM_KEYDOWN:
            m_keys[wparam].m_state = e_button_state::pressed;
            break;
        case WM_KEYUP:
            m_keys[wparam].m_state = e_button_state::idle;
            break;

            /// Side mouse buttons
        case WM_XBUTTONDOWN:
        case WM_XBUTTONDBLCLK:
            if (GET_XBUTTON_WPARAM(wparam) & XBUTTON1)
                m_keys[VK_XBUTTON1].m_state = e_button_state::pressed;
            else if (GET_XBUTTON_WPARAM(wparam) & XBUTTON2)
                m_keys[VK_XBUTTON2].m_state = e_button_state::pressed;
            break;
        case WM_XBUTTONUP:
            if (GET_XBUTTON_WPARAM(wparam) & XBUTTON1)
                m_keys[VK_XBUTTON1].m_state = e_button_state::idle;
            else if (GET_XBUTTON_WPARAM(wparam) & XBUTTON2)
                m_keys[VK_XBUTTON2].m_state = e_button_state::idle;
            break;

            /// System keys
        case WM_SYSKEYDOWN:
            m_keys[wparam].m_state = e_button_state::pressed;
            break;
        case WM_SYSKEYUP:
            m_keys[wparam].m_state = e_button_state::idle;
            break;

            /// Middle button
        case WM_MBUTTONDOWN:
        case WM_MBUTTONDBLCLK:
            m_keys[VK_MBUTTON].m_state = e_button_state::pressed;
            break;
        case WM_MBUTTONUP:
            m_keys[VK_MBUTTON].m_state = e_button_state::idle;
            break;

            /// Left mouse button
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
            m_keys[VK_LBUTTON].m_state = e_button_state::pressed;
            break;
        case WM_LBUTTONUP:
            m_keys[VK_LBUTTON].m_state = e_button_state::idle;
            break;

            /// Right mouse button
        case WM_RBUTTONDOWN:
        case WM_RBUTTONDBLCLK:
            m_keys[VK_RBUTTON].m_state = e_button_state::pressed;
            break;
        case WM_RBUTTONUP:
            m_keys[VK_RBUTTON].m_state = e_button_state::idle;
            break;
        default:
            break;
        }

        hack::menu::toggle();
        hack::bootstrap::handle_input();

        // ImGui can be uninitialized when the first messages arrive
        if (ImGui::GetCurrentContext())
            ImGui_ImplWin32_WndProcHandler(hwnd, msg, wparam, lparam);

        // if (hack::menu::opened && (msg == WM_MOUSEMOVE || msg == WM_MOUSEWHEEL))
        //    return true;

        return CallWindowProcW(_original ? _original : DefWindowProcW, hwnd, msg, wparam, lparam);
    }

    key_info_t& get(const int key) {
        return m_keys.at(key);
    }
} // namespace util::input