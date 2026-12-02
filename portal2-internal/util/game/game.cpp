#include "game.hpp"
#include "sdk/portal.hpp"
#include <Windows.h>

namespace util::game {
    namespace {
        InputContext_t* context = nullptr;
    }

    // menu opened: take over the input stack, show the OS cursor and release
    // mouse capture so ImGui can be driven by the real mouse.
    void lock_cursor() {
        if (!portal::input_stacksys)
            return;

        if (!context)
            context = portal::input_stacksys->push_input_context();

        if (!context)
            return;

        portal::input_stacksys->enable_input_context(context, true);
        portal::input_stacksys->set_cursor_visible(context, true);
        portal::input_stacksys->set_mouse_capture(context, false);
        ClipCursor(nullptr);
    }

    // menu closed: hand input back to the game. No cursor warping here - the
    // old SetCursorPosition call used the ImGui display size, which is (0,0)
    // before the first rendered frame and teleported the cursor to the corner.
    void unlock_cursor() {
        if (!portal::input_stacksys || !context)
            return;

        portal::input_stacksys->enable_input_context(context, false);

        // drop deltas accumulated while the menu was open so the camera does
        // not snap when the game regains input
        if (portal::input_sys) {
            int x = 0;
            int y = 0;
            portal::input_sys->get_raw_mouse_accumulators(&x, &y);
        }
    }
} // namespace util::game
