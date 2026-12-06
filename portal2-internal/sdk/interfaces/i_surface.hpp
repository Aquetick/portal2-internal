#pragma once
#include "util/mem/mem.hpp"

class i_surface {
public:
    void unlock_cursor() {
        // @xref: "8B 81 ? ? ? ? 6A 00 " [vguimatsurface.dll]
        util::mem::virtual_function<void(__thiscall*)(void*)>(this, 64)(this);
    }

    // IsCursorVisible — returns true when mouse cursor is shown (chat/console open)
    // vtable index varies by build; 74 is typical for Source 2013 vguimatsurface. SEH guarded.
    bool is_cursor_visible() {
        using fn_t = bool(__thiscall*)(void*);
        auto fn = util::mem::virtual_function<fn_t>(this, 74);
        if (!fn)
            return false;
        __try {
            return fn(this);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }
};