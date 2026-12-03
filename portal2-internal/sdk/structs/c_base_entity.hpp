#pragma once
#include "sdk/misc/ang_t.hpp"
#include "sdk/misc/vec_t.hpp"
#include "util/mem/mem.hpp"

class c_base_player;
class c_clientclass;

#define NETVAR(t, n, off)                                                           \
    t& n() {                                                                        \
        return *reinterpret_cast<t*>(reinterpret_cast<std::uintptr_t>(this) + off); \
    }

class c_base_entity {
public:
    NETVAR(vec3_t, m_vecOrigin, 0x12c);
    NETVAR(ang_t, m_angRotation, 0x120);
    NETVAR(int, m_nModelIndex, 0x350);
    NETVAR(int, m_fEffects, 0xe8);
    NETVAR(int, m_iTeamNum, 0xec);
    NETVAR(char, m_MoveType, 0x114); // CBaseEntity::m_MoveType, MOVETYPE_NOCLIP = 8

    c_clientclass* get_client_class() {
        return util::mem::virtual_function<c_clientclass*(__thiscall*)(void*)>(this, 2)(this);
    }

    // CBaseEntity::GetClassname() — returns entity classname string (e.g. "prop_floor_button")
    // vtable index 5 on most Source builds, SEH guarded.
    const char* get_classname() {
        using fn_t = const char*(__thiscall*)(void*);
        auto fn = util::mem::virtual_function<fn_t>(this, 5);
        if (fn) {
            __try {
                const char* name = fn(this);
                if (name && name[0] != '\0')
                    return name;
            } __except (EXCEPTION_EXECUTE_HANDLER) {
            }
        }
        return "?";
    }

    bool is_player() {
        return util::mem::virtual_function<bool(__thiscall*)(void*)>(this, 149)(this);
    }

    // CBaseEntity::StartTouch(CBaseEntity *pOther) — vtable index varies by build,
    // guarded by SEH so a wrong index only means "no touch this tick", never a crash.
    void start_touch(c_base_entity* p_other) {
        using fn_t = void(__thiscall*)(void*, void*);
        auto fn = util::mem::virtual_function<fn_t>(this, 22);
        if (fn) {
            __try {
                fn(this, p_other);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
            }
        }
    }

    // CBaseEntity::SetMoveType(MoveType_t) — vtable index varies by build, SEH guarded.
    // MOVETYPE_WALK = 1, MOVETYPE_NOCLIP = 8
    void set_move_type(int move_type) {
        using fn_t = void(__thiscall*)(void*, int);
        auto fn = util::mem::virtual_function<fn_t>(this, 45);
        if (fn) {
            __try {
                fn(this, move_type);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
            }
        }
    }

    // CBaseEntity::GetMoveType() — vtable index varies by build, SEH guarded.
    int get_move_type() {
        using fn_t = int(__thiscall*)(void*);
        auto fn = util::mem::virtual_function<fn_t>(this, 46);
        if (fn) {
            __try {
                return fn(this);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
            }
        }
        return 1;
    }
};
