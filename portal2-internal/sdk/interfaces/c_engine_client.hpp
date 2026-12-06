#pragma once
#include "util/mem/mem.hpp"

class c_engine_client {
public:
    int get_local_player() {
        return util::mem::virtual_function<int(__thiscall*)(void*)>(this, 12)(this);
    }

    // VEngineClient::ServerCmd. Fully guarded: SEH catches faults, and ESP is
    // restored after the call so any arg-count mismatch can't corrupt the stack.
    void server_cmd(const char* cmd) {
        void* fn = util::mem::virtual_function<void*>(this, 6);
        if (!fn || !cmd)
            return;
        __try {
            DWORD esp0 = 0;
            void* self = this;
            const char* arg = cmd;
            __asm {
                mov esp0, esp
                push 1
                push arg
                mov ecx, self
                call DWORD PTR [fn]
                mov esp, esp0
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }

    // VEngineClient::GetViewAngles (index 18) / SetViewAngles (index 19)
    void get_view_angles(ang_t& angles) {
        using fn_t = void(__thiscall*)(void*, ang_t&);
        auto fn = util::mem::virtual_function<fn_t>(this, 18);
        if (fn)
            fn(this, angles);
    }

    void set_view_angles(const ang_t& angles) {
        using fn_t = void(__thiscall*)(void*, const ang_t&);
        auto fn = util::mem::virtual_function<fn_t>(this, 19);
        if (fn)
            fn(this, angles);
    }

    // VEngineClient::IsPaused — index 91 on Source 2013 builds, SEH guarded.
    bool is_paused() {
        using fn_t = bool(__thiscall*)(void*);
        auto fn = util::mem::virtual_function<fn_t>(this, 91);
        if (!fn)
            return false;
        __try {
            return fn(this);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

    // VEngineClient::IsConsoleVisible — index 95 on Source 2013 builds, SEH guarded.
    bool is_console_visible() {
        using fn_t = bool(__thiscall*)(void*);
        auto fn = util::mem::virtual_function<fn_t>(this, 95);
        if (!fn)
            return false;
        __try {
            return fn(this);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }
};
