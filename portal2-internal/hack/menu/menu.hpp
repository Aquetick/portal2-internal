#pragma once
#include "ui/imgui_custom.hpp"

namespace hack::menu {
    constexpr float_t kMenuWidth = 748.f;
    constexpr float_t kMenuHeight = 576.f;

    inline bool opened = false;

    void render();
    void toggle();
    void setup();
} // namespace hack::menu
