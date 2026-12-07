#include "menu.hpp"

#include "hack/cfg/cfg.hpp"
#include "hack/hack.hpp"
#include "util/util.hpp"

#include <Windows.h>
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>

namespace hack::menu {
    namespace {
        // ---------------------------------------------------------------------
        // layout
        // ---------------------------------------------------------------------
        const ImVec2 kShellSize(kMenuWidth, kMenuHeight);
        constexpr float kSidebarWidth = 158.f;
        constexpr float kToolbarHeight = 56.f;
        constexpr float kCol1X = 167.f;
        constexpr float kCol2X = 458.f;
        constexpr float kCol1W = 281.f;
        constexpr float kCol2W = 277.f;
        constexpr float kTopY = 84.f;
        constexpr float kBottomY = 340.f;
        constexpr float kCardH = 221.f;
        constexpr float kRowH = 37.f;

        // ---------------------------------------------------------------------
        // typography
        // ---------------------------------------------------------------------
        constexpr float kTextBody = 15.f;
        constexpr float kTextControl = 14.f;
        constexpr float kTextSmall = 12.f;
        constexpr float kTextCaption = 10.f;
        constexpr float kTextTitle = 16.f;
        constexpr float kTextIcon = 13.f;

        // ---------------------------------------------------------------------
        // palette
        // ---------------------------------------------------------------------
        constexpr ImU32 col_shell = IM_COL32(13, 15, 22, 246);
        constexpr ImU32 col_sidebar = IM_COL32(18, 21, 30, 248);
        constexpr ImU32 col_toolbar = IM_COL32(11, 13, 20, 246);
        constexpr ImU32 col_card = IM_COL32(17, 19, 27, 232);
        constexpr ImU32 col_control = IM_COL32(24, 27, 37, 255);
        constexpr ImU32 col_control_hover = IM_COL32(31, 38, 54, 255);
        constexpr ImU32 col_selected = IM_COL32(39, 43, 54, 255);
        constexpr ImU32 col_border = IM_COL32(32, 35, 46, 255);
        constexpr ImU32 col_divider = IM_COL32(28, 31, 40, 255);
        constexpr ImU32 col_text = IM_COL32(217, 219, 226, 255);
        constexpr ImU32 col_text_bright = IM_COL32(232, 234, 240, 255);
        constexpr ImU32 col_text_muted = IM_COL32(146, 150, 162, 255);
        constexpr ImU32 col_text_faint = IM_COL32(94, 99, 112, 255);
        constexpr ImU32 col_text_value = IM_COL32(166, 169, 179, 255);
        constexpr ImU32 col_toggle_off = IM_COL32(132, 144, 156, 255);
        constexpr ImU32 col_thumb = IM_COL32(248, 249, 252, 255);
        constexpr ImU32 col_ok = IM_COL32(90, 220, 140, 255);

        // ---------------------------------------------------------------------
        // fonts
        // ---------------------------------------------------------------------
        ImFont* font_regular = nullptr;
        ImFont* font_bold = nullptr;
        bool icon_font_loaded = false;

        // Only the glyphs this menu actually uses are baked into the atlas.
        const ImWchar icon_ranges[] = {
            0xF007, 0xF007, // user
            0xF011, 0xF011, // power
            0xF013, 0xF013, // gear
            0xF021, 0xF021, // sync
            0xF03A, 0xF03A, // list
            0xF03E, 0xF03E, // image
            0xF05A, 0xF05A, // info
            0xF05B, 0xF05B, // crosshairs
            0xF06E, 0xF06E, // eye
            0xF078, 0xF078, // chevron down
            0xF0AC, 0xF0AC, // globe
            0xF0C7, 0xF0C7, // save
            0xF0E7, 0xF0E7, // bolt
            0xF11C, 0xF11C, // keyboard
            0xF1DE, 0xF1DE, // sliders
            0xF3ED, 0xF3ED, // shield
            0xF522, 0xF522, // dice
            0xF53F, 0xF53F, // palette
            0xF5FD, 0xF5FD, // layer group
            0xF70E, 0xF70E, // running
            0xF8CC, 0xF8CC, // mouse
            0
        };

        constexpr const char* icon_bolt = "\xEF\x83\xA7";
        constexpr const char* icon_globe = "\xEF\x82\xAC";
        constexpr const char* icon_eye = "\xEF\x81\xAE";
        constexpr const char* icon_sliders = "\xEF\x87\x9E";
        constexpr const char* icon_gear = "\xEF\x80\x93";
        constexpr const char* icon_rocket = "\xEF\x85\xB5";
        constexpr const char* icon_save = "\xEF\x83\x87";
        constexpr const char* icon_chevron = "\xEF\x81\xB8";
        constexpr const char* icon_palette = "\xEF\x94\xBF";
        constexpr const char* icon_shield = "\xEF\x8F\xAD";
        constexpr const char* icon_power = "\xEF\x80\x91";
        constexpr const char* icon_keyboard = "\xEF\x84\x9C";
        constexpr const char* icon_sync = "\xEF\x80\xA1";
        constexpr const char* icon_dice = "\xEF\x94\xA2";

        // ---------------------------------------------------------------------
        // state
        // ---------------------------------------------------------------------
        enum class page_t : int {
            movement = 0,
            portals,
            visuals,
            misc,
            boost,
            config,
            count
        };

        struct menu_state_t {
            page_t page = page_t::movement;
            page_t previous = page_t::movement;
            float page_mix = 1.f;
            float reveal = 1.f;
            ImVec2 pos{};
            bool pos_ready = false;
            int* listening_key = nullptr;
            double saved_at = -100.0;
        };

        menu_state_t g;

        std::filesystem::path module_directory() {
            HMODULE module = nullptr;
            GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               reinterpret_cast<LPCWSTR>(&g), &module);

            wchar_t path[MAX_PATH]{};
            if (!module || !GetModuleFileNameW(module, path, MAX_PATH))
                return {};

            return std::filesystem::path(path).parent_path();
        }

        void load_fonts() {
            ImGuiIO& io = ImGui::GetIO();
            const auto dir = module_directory() / "fonts";
            const auto medium = dir / "SSTMedium.TTF";
            const auto bold = dir / "SSTBold.TTF";
            const auto awesome = dir / "fa-solid-900.ttf";

            ImFontConfig body_cfg;
            body_cfg.OversampleH = 2;
            body_cfg.OversampleV = 1;
            body_cfg.PixelSnapH = true;

            if (std::filesystem::exists(medium))
                font_regular = io.Fonts->AddFontFromFileTTF(medium.string().c_str(), kTextBody, &body_cfg, io.Fonts->GetGlyphRangesDefault());

            if (!font_regular)
                font_regular = io.Fonts->AddFontDefault();

            if (std::filesystem::exists(awesome)) {
                ImFontConfig merge;
                merge.MergeMode = true;
                merge.PixelSnapH = true;
                merge.GlyphMinAdvanceX = kTextIcon;
                io.Fonts->AddFontFromFileTTF(awesome.string().c_str(), kTextIcon, &merge, icon_ranges);
                icon_font_loaded = true;
            }

            if (std::filesystem::exists(bold)) {
                ImFontConfig bold_cfg;
                bold_cfg.OversampleH = 2;
                bold_cfg.OversampleV = 1;
                bold_cfg.PixelSnapH = true;
                font_bold = io.Fonts->AddFontFromFileTTF(bold.string().c_str(), kTextTitle, &bold_cfg, io.Fonts->GetGlyphRangesDefault());

                if (font_bold && std::filesystem::exists(awesome)) {
                    ImFontConfig merge;
                    merge.MergeMode = true;
                    merge.PixelSnapH = true;
                    merge.GlyphMinAdvanceX = kTextIcon;
                    io.Fonts->AddFontFromFileTTF(awesome.string().c_str(), kTextIcon, &merge, icon_ranges);
                }
            }

            if (!font_bold)
                font_bold = font_regular;

            io.FontDefault = font_regular;
        }

        // ---------------------------------------------------------------------
        // drawing helpers
        // ---------------------------------------------------------------------
        ImU32 accent(int alpha = 255) {
            return IM_COL32(opts::menu_accent.r, opts::menu_accent.g, opts::menu_accent.b, alpha);
        }

        ImU32 mix(ImU32 a, ImU32 b, float t) {
            return ImGui::ColorConvertFloat4ToU32(ImLerp(ImGui::ColorConvertU32ToFloat4(a), ImGui::ColorConvertU32ToFloat4(b), ImSaturate(t)));
        }

        float motion(ImGuiID id, float target, float speed = 16.f, float initial = -1.f) {
            float* value = ImGui::GetStateStorage()->GetFloatRef(id, initial < 0.f ? target : initial);
            *value = ImLerp(*value, target, 1.f - std::exp(-speed * ImGui::GetIO().DeltaTime));
            if (std::fabs(*value - target) < 0.0005f)
                *value = target;
            return *value;
        }

        const char* ico(const char* glyph, const char* fallback = "") {
            return icon_font_loaded ? glyph : fallback;
        }

        void text(ImDrawList* d, ImVec2 p, ImU32 color, const char* value, float size = kTextBody, ImFont* font = nullptr) {
            d->AddText(font ? font : font_regular, size, p, color, value);
        }

        void text_y(ImDrawList* d, float x, float y, float h, ImU32 color, const char* value, float size = kTextBody, ImFont* font = nullptr) {
            ImFont* f = font ? font : font_regular;
            const float th = f->CalcTextSizeA(size, FLT_MAX, 0.f, value).y;
            text(d, ImVec2(x, y + std::floor((h - th) * 0.5f)), color, value, size, f);
        }

        void text_right(ImDrawList* d, float right, float y, float h, ImU32 color, const char* value, float size = kTextControl) {
            const float w = font_regular->CalcTextSizeA(size, FLT_MAX, 0.f, value).x;
            text_y(d, right - w, y, h, color, value, size);
        }

        bool hit(const char* id, ImVec2 p, ImVec2 size) {
            ImGui::SetCursorScreenPos(p);
            return ImGui::InvisibleButton(id, size);
        }

        std::string key_name(int vk) {
            if (vk <= 0)
                return "None";

            switch (vk) {
            case VK_LBUTTON: return "Mouse 1";
            case VK_RBUTTON: return "Mouse 2";
            case VK_MBUTTON: return "Mouse 3";
            case VK_XBUTTON1: return "Mouse 4";
            case VK_XBUTTON2: return "Mouse 5";
            case VK_SPACE: return "Space";
            case VK_TAB: return "Tab";
            case VK_SHIFT: return "Shift";
            case VK_CONTROL: return "Ctrl";
            case VK_MENU: return "Alt";
            case VK_ESCAPE: return "Escape";
            case VK_RETURN: return "Enter";
            case VK_BACK: return "Backspace";
            case VK_CAPITAL: return "Caps Lock";
            case VK_UP: return "Up";
            case VK_DOWN: return "Down";
            case VK_LEFT: return "Left";
            case VK_RIGHT: return "Right";
            default: break;
            }

            if (vk >= 'A' && vk <= 'Z')
                return std::string(1, static_cast<char>(vk));
            if (vk >= '0' && vk <= '9')
                return std::string(1, static_cast<char>(vk));
            if (vk >= VK_F1 && vk <= VK_F24) {
                char buf[8]{};
                snprintf(buf, sizeof(buf), "F%d", vk - VK_F1 + 1);
                return buf;
            }

            char buf[16]{};
            snprintf(buf, sizeof(buf), "0x%02X", vk);
            return buf;
        }

        void consume_pressed() {
            for (auto& key : util::input::m_keys) {
                if (key.m_state == util::input::e_button_state::pressed)
                    key.m_state = util::input::e_button_state::held;
            }
        }

        // ---------------------------------------------------------------------
        // controls
        // ---------------------------------------------------------------------
        bool button(ImDrawList* d, const char* id, ImVec2 p, ImVec2 size, const char* label, bool primary = false) {
            ImGui::PushID(id);
            const bool clicked = hit("##btn", p, size);
            const ImGuiID iid = ImGui::GetID("##btn");
            const float hover = motion(iid ^ 0x7133u, ImGui::IsItemHovered() ? 1.f : 0.f, 20.f);
            const bool active = ImGui::IsItemActive();
            ImGui::PopID();

            ImU32 bg = primary ? mix(accent(), IM_COL32(255, 255, 255, 255), hover * 0.12f) : mix(col_control, col_control_hover, hover);
            if (active)
                bg = mix(bg, IM_COL32(255, 255, 255, 255), 0.08f);

            d->AddRectFilled(p, p + size, bg, 5);
            d->AddRect(p, p + size, primary ? mix(accent(), IM_COL32(255, 255, 255, 255), 0.2f) : mix(col_border, accent(), hover), 5);

            const float tw = font_regular->CalcTextSizeA(kTextControl, FLT_MAX, 0.f, label).x;
            text_y(d, p.x + (size.x - tw) * 0.5f, p.y, size.y, primary ? IM_COL32(255, 255, 255, 255) : col_text, label, kTextControl);
            return clicked;
        }

        bool toggle(ImDrawList* d, const char* id, ImVec2 p, bool* value, bool enabled = true) {
            ImGui::PushID(id);
            const bool pressed = hit("##toggle", p - ImVec2(5, 6), ImVec2(39, 30));
            const ImGuiID iid = ImGui::GetID("##toggle");
            const bool visual_on = enabled && *value;
            const float on = motion(iid ^ 0x55aa721u, visual_on ? 1.f : 0.f, 19.f);
            const float hover = motion(iid ^ 0x118a0u, enabled && ImGui::IsItemHovered() ? 1.f : 0.f, 20.f);
            ImGui::PopID();

            const bool clicked = enabled && pressed;
            if (clicked)
                *value = !*value;

            d->AddRectFilled(p - ImVec2(1.f + hover, 1.f + hover), p + ImVec2(30.f + hover, 19.f + hover), accent(static_cast<int>(45.f * hover)), 10.f);
            d->AddRectFilled(p, p + ImVec2(29.f, 18.f), mix(col_toggle_off, accent(), on), 9.f);
            d->AddCircleFilled(p + ImVec2(ImLerp(9.f, 20.f, on), 9.f), 7.f, mix(IM_COL32(133, 144, 156, 255), col_thumb, on));
            return clicked;
        }

        void row_label(ImDrawList* d, ImVec2 card, float width, int row, const char* label, bool disabled = false) {
            const float y = card.y + row * kRowH;
            if (row)
                d->AddLine(ImVec2(card.x + 12.f, y), ImVec2(card.x + width - 12.f, y), col_divider);
            text_y(d, card.x + 13.f, y, kRowH, disabled ? col_text_faint : col_text, label);
        }

        bool toggle_row(ImDrawList* d, ImVec2 card, float width, int row, const char* id, const char* label, bool* value, bool enabled = true) {
            row_label(d, card, width, row, label, !enabled);
            return toggle(d, id, ImVec2(card.x + width - 43.f, card.y + row * kRowH + 9.f), value, enabled);
        }

        bool slider_row(ImDrawList* d, ImVec2 card, float width, int row, const char* id, const char* label, float* value, float min, float max,
                        const char* fmt, bool log_scale = false, bool integer = false) {
            row_label(d, card, width, row, label);

            const float y = card.y + row * kRowH;
            const ImVec2 start(card.x + width - 145.f, y + 18.f);
            const float track_w = 80.f;
            const float clamped = ImClamp(*value, min, max);
            const float t = log_scale ? (std::log(clamped / min) / std::log(max / min)) : ((clamped - min) / (max - min));

            ImGui::PushID(id);
            hit("##slider", start - ImVec2(5.f, 8.f), ImVec2(track_w + 10.f, 19.f));
            bool changed = false;

            if (ImGui::IsItemActive()) {
                const float nt = ImClamp((ImGui::GetIO().MousePos.x - start.x) / track_w, 0.f, 1.f);
                float next = log_scale ? min * std::pow(max / min, nt) : min + nt * (max - min);
                if (integer)
                    next = static_cast<float>(std::lround(next));
                if (next != *value) {
                    *value = next;
                    changed = true;
                }
            }

            const ImGuiID iid = ImGui::GetID("##slider");
            const float shown = motion(iid ^ 0xa8f1u, ImClamp(t, 0.f, 1.f), 14.f, ImClamp(t, 0.f, 1.f));
            ImGui::PopID();

            d->AddRectFilled(start, start + ImVec2(track_w, 3.f), IM_COL32(34, 38, 48, 255), 2.f);
            d->AddRectFilled(start, start + ImVec2(track_w * shown, 3.f), accent(), 2.f);
            d->AddCircleFilled(start + ImVec2(track_w * shown, 1.5f), 5.5f, col_thumb);

            const ImVec2 pill(card.x + width - 55.f, y + 8.f);
            d->AddRectFilled(pill, pill + ImVec2(42.f, 21.f), col_control, 5.f);

            char buf[64]{};
            snprintf(buf, sizeof(buf), fmt, *value);
            const float pw = font_regular->CalcTextSizeA(kTextControl, FLT_MAX, 0.f, buf).x;
            text_y(d, pill.x + (42.f - pw) * 0.5f, pill.y, 21.f, col_text_value, buf, kTextControl);
            return changed;
        }

        bool int_slider_row(ImDrawList* d, ImVec2 card, float width, int row, const char* id, const char* label, int* value, int min, int max) {
            float f = static_cast<float>(*value);
            if (!slider_row(d, card, width, row, id, label, &f, static_cast<float>(min), static_cast<float>(max), "%.0f", false, true))
                return false;
            *value = static_cast<int>(std::lround(f));
            return true;
        }

        bool select_row(ImDrawList* d, ImVec2 card, float width, int row, const char* id, const char* label, int* value, const char* const* options, int count) {
            row_label(d, card, width, row, label);

            const float y = card.y + row * kRowH;
            const float cw = ImMin(134.f, width * 0.48f);
            const ImVec2 cp(card.x + width - cw - 13.f, y + 7.f);

            ImGui::PushID(id);
            const bool clicked = hit("##select", cp, ImVec2(cw, 23.f));
            const ImGuiID iid = ImGui::GetID("##select");
            const float hover = motion(iid ^ 0x6161u, ImGui::IsItemHovered() ? 1.f : 0.f, 20.f);
            const int selected = ImClamp(*value, 0, count - 1);

            d->AddRectFilled(cp, cp + ImVec2(cw, 23.f), mix(col_control, col_control_hover, hover), 5.f);
            d->AddRect(cp, cp + ImVec2(cw, 23.f), mix(col_border, accent(), hover), 5.f);
            text_y(d, cp.x + 7.f, cp.y, 23.f, col_text_value, options[selected], kTextControl);
            d->AddLine(cp + ImVec2(cw - 13.f, 9.f), cp + ImVec2(cw - 9.f, 13.f), col_text_muted, 1.f);
            d->AddLine(cp + ImVec2(cw - 9.f, 13.f), cp + ImVec2(cw - 5.f, 9.f), col_text_muted, 1.f);

            if (clicked)
                ImGui::OpenPopup("##select");

            bool changed = false;
            ImGui::SetCursorScreenPos(cp + ImVec2(0.f, 26.f));
            ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(0.078f, 0.078f, 0.113f, 0.98f));
            ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.20f, 0.21f, 0.26f, 1.f));
            ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.29f, 0.49f, 1.f, 0.22f));
            ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0.29f, 0.49f, 1.f, 0.32f));
            ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(0.29f, 0.49f, 1.f, 0.42f));
            ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 10.f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.f, 8.f));
            if (ImGui::BeginPopup("##select")) {
                for (int i = 0; i < count; ++i) {
                    if (ImGui::Selectable(options[i], i == selected)) {
                        *value = i;
                        changed = true;
                        ImGui::CloseCurrentPopup();
                    }
                }
                ImGui::EndPopup();
            }
            ImGui::PopStyleVar(2);
            ImGui::PopStyleColor(5);
            ImGui::PopID();
            return changed;
        }

        bool color_row(ImDrawList* d, ImVec2 card, float width, int row, const char* id, const char* label, color_t* color) {
            row_label(d, card, width, row, label);

            const float y = card.y + row * kRowH;
            const ImVec2 sw(card.x + width - 73.f, y + 9.f);

            ImGui::PushID(id);
            const bool clicked = hit("##swatch", sw, ImVec2(20.f, 20.f));
            const ImGuiID iid = ImGui::GetID("##swatch");
            const float hover = motion(iid ^ 0x51a7u, ImGui::IsItemHovered() ? 1.f : 0.f, 20.f);

            d->AddRectFilled(sw, sw + ImVec2(20.f, 20.f), IM_COL32(color->r, color->g, color->b, 255), 5.f);
            d->AddRect(sw, sw + ImVec2(20.f, 20.f), mix(col_border, accent(), hover), 5.f);

            toggle(d, "##rainbow", ImVec2(card.x + width - 43.f, y + 9.f), &color->rainbow.enabled);

            if (clicked)
                ImGui::OpenPopup("##picker");

            ImGui::SetCursorScreenPos(sw + ImVec2(0.f, 24.f));
            ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(0.078f, 0.078f, 0.113f, 0.98f));
            ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.20f, 0.21f, 0.26f, 1.f));
            ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 10.f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.f, 10.f));
            if (ImGui::BeginPopup("##picker")) {
                float values[4] = {color->r / 255.f, color->g / 255.f, color->b / 255.f, color->a / 255.f};
                if (ImGui::ColorPicker4("##picker4", values, ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_NoSidePreview | ImGuiColorEditFlags_NoInputs))
                    color->apply(static_cast<color_t::channel_flt_t>(values[0]), static_cast<color_t::channel_flt_t>(values[1]),
                                 static_cast<color_t::channel_flt_t>(values[2]), static_cast<color_t::channel_flt_t>(values[3]));
                ImGui::EndPopup();
            }
            ImGui::PopStyleVar(2);
            ImGui::PopStyleColor(2);
            ImGui::PopID();
            return clicked;
        }

        bool key_row(ImDrawList* d, ImVec2 card, float width, int row, const char* id, const char* label, int* key) {
            row_label(d, card, width, row, label);

            const float y = card.y + row * kRowH;
            const float cw = ImMin(126.f, width * 0.46f);
            const ImVec2 cp(card.x + width - cw - 13.f, y + 7.f);

            ImGui::PushID(id);
            const bool clicked = hit("##key", cp, ImVec2(cw, 23.f));
            const bool right_clicked = ImGui::IsItemClicked(1);
            const ImGuiID iid = ImGui::GetID("##key");
            const float hover = motion(iid ^ 0x4b31u, ImGui::IsItemHovered() ? 1.f : 0.f, 20.f);
            ImGui::PopID();

            const bool listening = g.listening_key == key;
            d->AddRectFilled(cp, cp + ImVec2(cw, 23.f), mix(col_control, col_control_hover, hover), 5.f);
            d->AddRect(cp, cp + ImVec2(cw, 23.f), listening ? accent() : mix(col_border, accent(), hover), 5.f);
            text_y(d, cp.x + 7.f, cp.y, 23.f, listening ? accent() : col_text_value, listening ? "press a key..." : key_name(*key).c_str(), kTextControl);

            if (clicked) {
                g.listening_key = key;
                consume_pressed();
            }
            if (right_clicked)
                *key = 0;
            return clicked;
        }

        bool action_row(ImDrawList* d, ImVec2 card, float width, int row, const char* id, const char* label, const char* button_label, bool primary = false) {
            row_label(d, card, width, row, label);
            const float y = card.y + row * kRowH;
            return button(d, id, ImVec2(card.x + width - 100.f, y + 7.f), ImVec2(87.f, 23.f), button_label, primary);
        }

        void info_row(ImDrawList* d, ImVec2 card, float width, int row, const char* label, const char* value) {
            row_label(d, card, width, row, label);
            const float y = card.y + row * kRowH;
            text_right(d, card.x + width - 13.f, y, kRowH, col_text_faint, value, kTextSmall);
        }

        void preset_row(ImDrawList* d, ImVec2 card, float width, int row, const char* label) {
            row_label(d, card, width, row, label);

            const float y = card.y + row * kRowH;
            const float bw = 62.f;
            const float gap = 6.f;
            float x = card.x + width - 13.f - (bw * 3.f + gap * 2.f);

            if (button(d, "preset_default", ImVec2(x, y + 7.f), ImVec2(bw, 23.f), "5", std::fabs(opts::airacceleration_value - 5.f) < 0.5f)) {
                opts::airacceleration_value = 5.f;
                features::misc::apply_acceleration();
            }
            x += bw + gap;
            if (button(d, "preset_csgo", ImVec2(x, y + 7.f), ImVec2(bw, 23.f), "12", std::fabs(opts::airacceleration_value - 12.f) < 0.5f)) {
                opts::airacceleration_value = 12.f;
                features::misc::apply_acceleration();
            }
            x += bw + gap;
            if (button(d, "preset_bhop", ImVec2(x, y + 7.f), ImVec2(bw, 23.f), "10000", std::fabs(opts::airacceleration_value - 10000.f) < 0.5f)) {
                opts::airacceleration_value = 10000.f;
                features::misc::apply_acceleration();
            }
        }

        void accent_presets(ImDrawList* d, ImVec2 card, float width, int row, const char* label) {
            row_label(d, card, width, row, label);

            const float y = card.y + row * kRowH;
            const float bw = 62.f;
            const float gap = 6.f;
            float x = card.x + width - 13.f - (bw * 3.f + gap * 2.f);

            if (button(d, "accent_blue", ImVec2(x, y + 7.f), ImVec2(bw, 23.f), "Blue")) {
                opts::menu_accent = color_t(75, 126, 255);
            }
            x += bw + gap;
            if (button(d, "accent_violet", ImVec2(x, y + 7.f), ImVec2(bw, 23.f), "Violet")) {
                opts::menu_accent = color_t(150, 96, 255);
            }
            x += bw + gap;
            if (button(d, "accent_green", ImVec2(x, y + 7.f), ImVec2(bw, 23.f), "Green")) {
                opts::menu_accent = color_t(72, 200, 140);
            }
        }

        void card(ImDrawList* d, ImVec2 p, ImVec2 size, const char* title) {
            text(d, p + ImVec2(12.f, -18.f), col_text_faint, title, kTextCaption);
            d->AddRectFilled(p, p + size, col_card, 13.f);
            d->AddRect(p, p + size, col_border, 13.f);
        }

        // ---------------------------------------------------------------------
        // pages
        // ---------------------------------------------------------------------
        void page_movement(ImDrawList* d, ImVec2 b) {
            const ImVec2 a = b + ImVec2(kCol1X, kTopY);
            const ImVec2 c = b + ImVec2(kCol2X, kTopY);
            const ImVec2 e = b + ImVec2(kCol1X, kBottomY);
            const ImVec2 f = b + ImVec2(kCol2X, kBottomY);

            card(d, a, ImVec2(kCol1W, kCardH), "MAIN");
            toggle_row(d, a, kCol1W, 0, "bhop", "Bunny hop", &opts::bhop);
            toggle_row(d, a, kCol1W, 1, "strafer", "Auto strafer", &opts::autostrafer);
            if (toggle_row(d, a, kCol1W, 2, "airacc_fix", "Air acceleration fix", &opts::airacceleration_fix))
                features::misc::airacceleration_fix();
            toggle_row(d, a, kCol1W, 3, "edgejump", "Edge jump", &opts::edgejump);
            toggle_row(d, a, kCol1W, 4, "edgejump_hold", "Edge jump hold", &opts::edgejump_hold, opts::edgejump);
            key_row(d, a, kCol1W, 5, "edgejump_key", "Edge jump key", &opts::edgejump_key);

            card(d, c, ImVec2(kCol2W, kCardH), "AIR ACCELERATION");
            if (slider_row(d, c, kCol2W, 0, "airacc_value", "Value", &opts::airacceleration_value, 1.f, 10000.f, "%.0f", true))
                features::misc::apply_acceleration();
            preset_row(d, c, kCol2W, 1, "Presets");
            if (action_row(d, c, kCol2W, 2, "airacc_apply", "Apply to game", "APPLY", true))
                features::misc::apply_acceleration();
            info_row(d, c, kCol2W, 3, "ConVar", "sv_paintairacceleration");
            char current[32]{};
            snprintf(current, sizeof(current), "%.0f", opts::airacceleration_value);
            info_row(d, c, kCol2W, 4, "Current", current);
            info_row(d, c, kCol2W, 5, "Range", "1 - 10000");

            card(d, e, ImVec2(kCol1W, kCardH), "VIEW");
            slider_row(d, e, kCol1W, 0, "fov", "Field of view", &opts::fov_value, 10.f, 160.f, "%.0f");
            if (action_row(d, e, kCol1W, 1, "fov_reset", "Reset field of view", "RESET"))
                opts::fov_value = 90.f;
            info_row(d, e, kCol1W, 2, "Default", "90");
            info_row(d, e, kCol1W, 3, "Range", "10 - 160");
            info_row(d, e, kCol1W, 4, "Applied", "on change");
            info_row(d, e, kCol1W, 5, "Mode", "camera override");

            card(d, f, ImVec2(kCol2W, kCardH), "CUSTOM ZOOM");
            toggle_row(d, f, kCol2W, 0, "custom_zoom", "Enabled", &opts::custom_zoom);
            key_row(d, f, kCol2W, 1, "custom_zoom_key", "Zoom key", &opts::custom_zoom_key);
            slider_row(d, f, kCol2W, 2, "custom_zoom_fov", "Zoom FOV", &opts::custom_zoom_fov, 10.f, 160.f, "%.0f");
            slider_row(d, f, kCol2W, 3, "custom_zoom_sens", "Zoom sensitivity", &opts::custom_zoom_sens, 0.1f, 1.f, "%.2f");
            if (action_row(d, f, kCol2W, 4, "zoom_reset", "Reset zoom settings", "RESET")) {
                opts::custom_zoom_fov = 30.f;
                opts::custom_zoom_sens = 0.5f;
            }
            info_row(d, f, kCol2W, 5, "Mode", "hold to zoom");
        }

        void page_portals(ImDrawList* d, ImVec2 b) {
            const ImVec2 a = b + ImVec2(kCol1X, kTopY);
            const ImVec2 c = b + ImVec2(kCol2X, kTopY);
            const ImVec2 e = b + ImVec2(kCol1X, kBottomY);
            const ImVec2 f = b + ImVec2(kCol2X, kBottomY);

            card(d, a, ImVec2(kCol1W, kCardH), "PLACEMENT");
            toggle_row(d, a, kCol1W, 0, "any_always", "Any surface (always)", &opts::portal_any_surface);
            toggle_row(d, a, kCol1W, 1, "any_hold", "Any surface (hold)", &opts::portal_any_surface_hold);
            key_row(d, a, kCol1W, 2, "any_key", "Hold key", &opts::portal_any_surface_key);
            if (action_row(d, a, kCol1W, 3, "any_reset", "Reset hold key", "RESET"))
                opts::portal_any_surface_key = 'X';
            info_row(d, a, kCol1W, 4, "ConVar", "placement_never_fail");
            info_row(d, a, kCol1W, 5, "ConVar", "placement_never_bump");

            const auto player_colors = [&](ImVec2 p, float width, const char* title, opts::portal_colors_t* colors, const char* id_prefix) {
                card(d, p, ImVec2(width, kCardH), title);

                char id1[64]{};
                char id2[64]{};
                snprintf(id1, sizeof(id1), "%s_p1", id_prefix);
                snprintf(id2, sizeof(id2), "%s_p2", id_prefix);

                color_row(d, p, width, 0, id1, "Portal 1", &colors->m_portal_1);
                color_row(d, p, width, 1, id2, "Portal 2", &colors->m_portal_2);

                char action_id[64]{};
                snprintf(action_id, sizeof(action_id), "%s_random", id_prefix);
                if (action_row(d, p, width, 2, action_id, "Randomize rainbow", "RANDOM"))
                    cfg::randomize_rainbow();

                snprintf(action_id, sizeof(action_id), "%s_reset", id_prefix);
                if (action_row(d, p, width, 3, action_id, "Reset colors", "RESET")) {
                    colors->m_portal_1 = color_t(255, 255, 100, 255);
                    colors->m_portal_2 = color_t(100, 255, 255, 255);
                }

                info_row(d, p, width, 4, "Toggle", "rainbow");
                info_row(d, p, width, 5, "Applied", "every frame");
            };

            player_colors(c, kCol2W, "PLAYER 1", &opts::portal_colors[0], "p1");
            player_colors(e, kCol1W, "PLAYER 2", &opts::portal_colors[1], "p2");

            card(d, f, ImVec2(kCol2W, kCardH), "REPORTAL");
            toggle_row(d, f, kCol2W, 0, "reportal_enabled", "Enabled", &opts::reportal_enabled);

            static const char* const reportal_modes[] = { "Flat", "Multiplier" };
            select_row(d, f, kCol2W, 1, "reportal_mode", "Mode", &opts::reportal_flat_mode, reportal_modes, 2);

            if (opts::reportal_flat_mode == 0) {
                slider_row(d, f, kCol2W, 2, "reportal_flat_boost", "Boost (units)", &opts::reportal_flat_boost, 0.f, 2000.f, "%.0f");
            }
            else {
                slider_row(d, f, kCol2W, 2, "reportal_multiplier", "Multiplier", &opts::reportal_multiplier, 2.f, 8.f, "%.1f");
            }
            key_row(d, f, kCol2W, 3, "reportal_boost_key", "Boost key", &opts::reportal_boost_key);
            toggle_row(d, f, kCol2W, 4, "reportal_reverse_enabled", "Reverse enabled", &opts::reportal_reverse_enabled);
            key_row(d, f, kCol2W, 5, "reportal_reverse_key", "Reverse key", &opts::reportal_reverse_key);
        }

        void page_visuals(ImDrawList* d, ImVec2 b) {
            const ImVec2 a = b + ImVec2(kCol1X, kTopY);
            const ImVec2 c = b + ImVec2(kCol2X, kTopY);
            const ImVec2 e = b + ImVec2(kCol1X, kBottomY);
            const ImVec2 f = b + ImVec2(kCol2X, kBottomY);

            static const char* const materials[] = {"Normal", "Flat"};

            const auto chams = [&](ImVec2 p, float width, const char* title, const char* id_prefix, opts::chams_opts_t* settings) {
                card(d, p, ImVec2(width, kCardH), title);

                char id[64]{};
                snprintf(id, sizeof(id), "%s_enabled", id_prefix);
                toggle_row(d, p, width, 0, id, "Enabled", &settings->m_enabled);

                snprintf(id, sizeof(id), "%s_material", id_prefix);
                select_row(d, p, width, 1, id, "Material", &settings->m_material, materials, 2);

                snprintf(id, sizeof(id), "%s_color", id_prefix);
                color_row(d, p, width, 2, id, "Color", &settings->m_color);

                snprintf(id, sizeof(id), "%s_reset", id_prefix);
                if (action_row(d, p, width, 3, id, "Reset color", "RESET"))
                    settings->m_color = color_t(255, 255, 255);

                snprintf(id, sizeof(id), "%s_rainbow", id_prefix);
                info_row(d, p, width, 4, "Toggle", "rainbow");
                info_row(d, p, width, 5, "Applied", "draw model");
            };

            chams(a, kCol1W, "PORTALGUN CHAMS", "portalgun", &opts::portal_gun_chams);
            chams(c, kCol2W, "CHELL CHAMS", "chell", &opts::chell_chams);

            card(d, e, ImVec2(kCol1W, kCardH), "MATERIALS");
            toggle_row(d, e, kCol1W, 0, "wheatley", "Wheatley chams", &opts::wheatley_chams.m_enabled);
            select_row(d, e, kCol1W, 1, "wheatley_material", "Wheatley material", &opts::wheatley_chams.m_material, materials, 2);
            color_row(d, e, kCol1W, 2, "wheatley_color", "Wheatley color", &opts::wheatley_chams.m_color);
            toggle_row(d, e, kCol1W, 3, "mat_ambient", "Ambient light", &opts::mat_ambient_light_enabled);
            color_row(d, e, kCol1W, 4, "mat_ambient_color", "Ambient color", &opts::mat_ambient_light_value);
            info_row(d, e, kCol1W, 5, "Mode", "client-side");

            card(d, f, ImVec2(kCol2W, kCardH), "WORLD");
            toggle_row(d, f, kCol2W, 0, "trails", "Player trails", &opts::trails);
            color_row(d, f, kCol2W, 1, "trails_color", "Trail color", &opts::trails_color);
            slider_row(d, f, kCol2W, 2, "trails_life", "Trail lifetime", &opts::trails_life_time, 1.f, 15.f, "%.1f");
            toggle_row(d, f, kCol2W, 3, "fullbright", "Fullbright", &opts::fullbright);
            toggle_row(d, f, kCol2W, 4, "nofog", "No fog", &opts::nofog);
            info_row(d, f, kCol2W, 5, "Applied", "on change");
        }

        void page_misc(ImDrawList* d, ImVec2 b) {
            const ImVec2 a = b + ImVec2(kCol1X, kTopY);
            const ImVec2 c = b + ImVec2(kCol2X, kTopY);
            const ImVec2 e = b + ImVec2(kCol1X, kBottomY);
            const ImVec2 f = b + ImVec2(kCol2X, kBottomY);

            card(d, a, ImVec2(kCol1W, kCardH), "HUD");
            toggle_row(d, a, kCol1W, 0, "speedometer", "Speedometer", &opts::speedometer);
            toggle_row(d, a, kCol1W, 1, "jump_stats", "Jump statistics", &opts::jump_stats);
            info_row(d, a, kCol1W, 2, "Speed unit", "hammer / s");
            info_row(d, a, kCol1W, 3, "Jump unit", "units");
            info_row(d, a, kCol1W, 4, "Renderer", "present overlay");
            info_row(d, a, kCol1W, 5, "Toggle", "instant");

            card(d, c, ImVec2(kCol2W, kCardH), "AIR DASH");
            toggle_row(d, c, kCol2W, 0, "air_dash_enabled", "Enabled", &opts::air_dash_enabled);
            key_row(d, c, kCol2W, 1, "air_dash_key", "Dash key", &opts::air_dash_key);
            slider_row(d, c, kCol2W, 2, "air_dash_impulse", "Dash impulse", &opts::air_dash_impulse, 0.f, 2000.f, "%.0f");
            int_slider_row(d, c, kCol2W, 3, "air_dash_cooldown", "Cooldown (ticks)", &opts::air_dash_cooldown_ticks, 0, 30);
            info_row(d, c, kCol2W, 4, "Mode", "dash in view direction");
            info_row(d, c, kCol2W, 5, "Usage", "single tap");

            card(d, e, ImVec2(kCol1W, kCardH), "PRACTICE");
            key_row(d, e, kCol1W, 0, "quicksave_key", "Quick save key", &opts::quicksave_key);
            key_row(d, e, kCol1W, 1, "quickload_key", "Quick load key", &opts::quickload_key);
            if (action_row(d, e, kCol1W, 2, "save_now", "Save checkpoint", "SAVE", true))
                portal::engine_client->server_cmd("save quick");
            if (action_row(d, e, kCol1W, 3, "load_now", "Load checkpoint", "LOAD"))
                portal::engine_client->server_cmd("load quick");
            info_row(d, e, kCol1W, 4, "Command", "save quick");
            info_row(d, e, kCol1W, 5, "Command", "load quick");

            card(d, f, ImVec2(kCol2W, kCardH), "SESSION");
            if (action_row(d, f, kCol2W, 0, "session_save", "Save config", "SAVE"))
                cfg::save("config");
            if (action_row(d, f, kCol2W, 1, "session_load", "Load config", "LOAD")) {
                cfg::read("config");
                features::misc::airacceleration_fix();
                features::misc::apply_acceleration();
            }
            if (action_row(d, f, kCol2W, 2, "session_random", "Randomize rainbow", "RANDOM"))
                cfg::randomize_rainbow();
            if (action_row(d, f, kCol2W, 3, "session_sync", "Sync rainbow", "SYNC"))
                cfg::sync_rainbow();
            info_row(d, f, kCol2W, 4, "Menu key", "INSERT / F2");
            info_row(d, f, kCol2W, 5, "Unload", "DELETE");
        }

        void page_boost(ImDrawList* d, ImVec2 b) {
            const ImVec2 a = b + ImVec2(kCol1X, kTopY);
            const ImVec2 c = b + ImVec2(kCol2X, kTopY);
            const ImVec2 e = b + ImVec2(kCol1X, kBottomY);
            const ImVec2 f = b + ImVec2(kCol2X, kBottomY);

            card(d, a, ImVec2(kCol1W, kCardH), "FORWARD BOOST");
            toggle_row(d, a, kCol1W, 0, "forward_boost_enabled", "Enabled", &opts::forward_boost_enabled);
            key_row(d, a, kCol1W, 1, "forward_boost_key", "Boost key", &opts::forward_boost_key);
            slider_row(d, a, kCol1W, 2, "forward_boost_impulse", "Boost impulse", &opts::forward_boost_impulse, 0.f, 2000.f, "%.0f");
            int_slider_row(d, a, kCol1W, 3, "forward_boost_cooldown", "Cooldown (ticks)", &opts::forward_boost_cooldown_ticks, 0, 30);
            info_row(d, a, kCol1W, 4, "Mode", "horizontal forward (R)");
            info_row(d, a, kCol1W, 5, "Usage", "single tap");

            card(d, c, ImVec2(kCol2W, kCardH), "BACKWARD BOOST");
            toggle_row(d, c, kCol2W, 0, "backward_boost_enabled", "Enabled", &opts::backward_boost_enabled);
            key_row(d, c, kCol2W, 1, "backward_boost_key", "Boost key", &opts::backward_boost_key);
            slider_row(d, c, kCol2W, 2, "backward_boost_impulse", "Boost impulse", &opts::backward_boost_impulse, 0.f, 2000.f, "%.0f");
            int_slider_row(d, c, kCol2W, 3, "backward_boost_cooldown", "Cooldown (ticks)", &opts::backward_boost_cooldown_ticks, 0, 30);
            info_row(d, c, kCol2W, 4, "Mode", "horizontal backward (Z)");
            info_row(d, c, kCol2W, 5, "Usage", "single tap");

            info_row(d, a, kCol1W, 6, "Description", "Impulse strictly forward along camera view (horizontal only)");
            info_row(d, c, kCol2W, 6, "Description", "Impulse strictly backward along camera view (horizontal only)");
        }

        void page_config(ImDrawList* d, ImVec2 b) {
            const ImVec2 a = b + ImVec2(kCol1X, kTopY);
            const ImVec2 c = b + ImVec2(kCol2X, kTopY);
            const ImVec2 e = b + ImVec2(kCol1X, kBottomY);
            const ImVec2 f = b + ImVec2(kCol2X, kBottomY);

            card(d, a, ImVec2(kCol1W, kCardH), "CONFIG FILE");
            if (action_row(d, a, kCol1W, 0, "cfg_save", "Save current config", "SAVE", true)) {
                cfg::save("config");
                g.saved_at = ImGui::GetTime();
            }
            if (action_row(d, a, kCol1W, 1, "cfg_load", "Load config", "LOAD")) {
                cfg::read("config");
                features::misc::airacceleration_fix();
                features::misc::apply_acceleration();
            }
            info_row(d, a, kCol1W, 2, "Name", "config.json");
            info_row(d, a, kCol1W, 3, "Directory", "c:\\portal2-internal");
            info_row(d, a, kCol1W, 4, "Auto-load", "on inject");
            info_row(d, a, kCol1W, 5, "Format", "json");

            card(d, c, ImVec2(kCol2W, kCardH), "RAINBOW");
            if (action_row(d, c, kCol2W, 0, "rainbow_sync", "Sync all colors", "SYNC"))
                cfg::sync_rainbow();
            if (action_row(d, c, kCol2W, 1, "rainbow_random", "Randomize phase", "RANDOM"))
                cfg::randomize_rainbow();
            info_row(d, c, kCol2W, 2, "Toggle", "next to color");
            info_row(d, c, kCol2W, 3, "Speed", "0.1 / second");
            info_row(d, c, kCol2W, 4, "Mode", "HSB cycle");
            info_row(d, c, kCol2W, 5, "Scope", "all color rows");

            card(d, e, ImVec2(kCol1W, kCardH), "APPEARANCE");
            color_row(d, e, kCol1W, 0, "menu_accent", "Menu accent", &opts::menu_accent);
            accent_presets(d, e, kCol1W, 1, "Accent presets");
            char accent_hex[32]{};
            snprintf(accent_hex, sizeof(accent_hex), "#%02X%02X%02X", opts::menu_accent.r, opts::menu_accent.g, opts::menu_accent.b);
            info_row(d, e, kCol1W, 2, "Current", accent_hex);
            info_row(d, e, kCol1W, 3, "Used by", "toggles / sliders");
            info_row(d, e, kCol1W, 4, "Rainbow", "supported");
            info_row(d, e, kCol1W, 5, "Saved", "yes");

            card(d, f, ImVec2(kCol2W, kCardH), "ABOUT");
            info_row(d, f, kCol2W, 0, "Menu", "NeverLuck");
            info_row(d, f, kCol2W, 1, "Build", "portal2-internal");
            info_row(d, f, kCol2W, 2, "Game", "Portal 2");
            info_row(d, f, kCol2W, 3, "Overlay", "Direct3D 9");
            info_row(d, f, kCol2W, 4, "Menu key", "INSERT / F2");
            info_row(d, f, kCol2W, 5, "Unload", "DELETE");
        }

        // ---------------------------------------------------------------------
        // shell
        // ---------------------------------------------------------------------
        const char* page_name(page_t page) {
            switch (page) {
            case page_t::movement: return "Movement";
            case page_t::portals: return "Portals";
            case page_t::visuals: return "Visuals";
            case page_t::misc: return "Miscellaneous";
            case page_t::boost: return "Boost";
            case page_t::config: return "Config";
            default: return "";
            }
        }

        void change_page(page_t next) {
            if (g.page == next)
                return;
            g.previous = g.page;
            g.page = next;
            g.page_mix = 0.f;
            g.listening_key = nullptr;
        }

        void nav(ImDrawList* d, ImVec2 base, int id, const char* glyph, const char* label, float y, page_t target) {
            const ImVec2 p = base + ImVec2(7.f, y);

            ImGui::PushID(id);
            const bool clicked = hit("##nav", p, ImVec2(140.f, 30.f));
            const ImGuiID iid = ImGui::GetID("##nav");
            const bool selected = g.page == target;
            const float r = motion(iid ^ 0x7771u, selected ? 1.f : ImGui::IsItemHovered() ? 0.48f : 0.f);
            ImGui::PopID();

            if (clicked)
                change_page(target);

            if (r > 0.001f)
                d->AddRectFilled(p, p + ImVec2(140.f, 30.f), mix(col_sidebar, col_selected, r), 6.f);

            text_y(d, p.x + 10.f, p.y, 30.f, mix(col_text_muted, accent(), r), ico(glyph, "-"), kTextIcon);
            text_y(d, p.x + 31.f, p.y, 30.f, mix(col_text_muted, col_text_bright, r), label);
        }

        void sidebar(ImDrawList* d, ImVec2 base) {
            d->AddRectFilled(base, base + ImVec2(kSidebarWidth, kShellSize.y), col_sidebar, 14.f, ImDrawFlags_RoundCornersLeft);
            d->AddRectFilled(base + ImVec2(kSidebarWidth - 13.f, 0.f), base + ImVec2(kSidebarWidth, kShellSize.y), col_sidebar);
            d->AddLine(base + ImVec2(kSidebarWidth, 0.f), base + ImVec2(kSidebarWidth, kShellSize.y), col_border);

            d->AddRectFilled(base + ImVec2(15.f, 11.f), base + ImVec2(45.f, 43.f), IM_COL32(8, 27, 48, 255), 7.f);
            text(d, base + ImVec2(21.f, 18.f), accent(), "NL", kTextTitle, font_bold);
            text(d, base + ImVec2(53.f, 14.f), col_text_bright, "NeverLuck", kTextTitle, font_bold);
            text(d, base + ImVec2(53.f, 33.f), col_text_faint, "Portal 2", 8.f);
            d->AddLine(base + ImVec2(10.f, 56.f), base + ImVec2(147.f, 56.f), col_border);

            text(d, base + ImVec2(16.f, 67.f), col_text_faint, "PLAYER", kTextCaption);
            nav(d, base, 0, icon_bolt, "Movement", 84.f, page_t::movement);
            nav(d, base, 1, icon_globe, "Portals", 120.f, page_t::portals);

            text(d, base + ImVec2(16.f, 169.f), col_text_faint, "COMMON", kTextCaption);
            nav(d, base, 2, icon_eye, "Visuals", 190.f, page_t::visuals);
            nav(d, base, 3, icon_sliders, "Miscellaneous", 226.f, page_t::misc);
            nav(d, base, 4, icon_rocket, "Boost", 262.f, page_t::boost);
            nav(d, base, 5, icon_gear, "Config", 298.f, page_t::config);

            text(d, base + ImVec2(16.f, 328.f), col_text_faint, "STATUS", kTextCaption);
            const auto status = [&](float y, const char* label, bool on) {
                d->AddCircleFilled(base + ImVec2(20.f, y + 9.f), 3.f, on ? col_ok : col_text_faint);
                text_y(d, base.x + 31.f, base.y + y, 18.f, on ? col_text_muted : col_text_faint, label, kTextSmall);
                text_right(d, base.x + 147.f, base.y + y, 18.f, on ? col_text : col_text_faint, on ? "on" : "off", kTextSmall);
            };
            status(346.f, "Bunny hop", opts::bhop);
            status(368.f, "Auto strafer", opts::autostrafer);
            status(390.f, "Any surface", opts::portal_any_surface);
            status(412.f, "Trails", opts::trails);

            const ImVec2 account = base + ImVec2(7.f, 531.f);
            d->AddRectFilled(account, account + ImVec2(140.f, 38.f), IM_COL32(20, 24, 33, 255), 6.f);
            const float pulse = 0.5f + 0.5f * std::sin(static_cast<float>(ImGui::GetTime()) * 3.f);
            d->AddCircleFilled(account + ImVec2(16.f, 19.f), 4.f, IM_COL32(90, 220, 140, static_cast<int>(160.f + 95.f * pulse)));
            text(d, account + ImVec2(28.f, 6.f), col_text, "Injected", kTextControl);
            text(d, account + ImVec2(28.f, 21.f), col_text_faint, "INSERT / F2", kTextSmall);
            text_y(d, account.x + 122.f, account.y, 38.f, col_text_faint, ico(icon_shield), kTextIcon);
        }

        void toolbar(ImDrawList* d, ImVec2 base) {
            d->AddRectFilled(base + ImVec2(kSidebarWidth, 0.f), base + ImVec2(kShellSize.x, kToolbarHeight), col_toolbar, 14.f,
                             ImDrawFlags_RoundCornersTopRight);
            d->AddLine(base + ImVec2(kSidebarWidth, kToolbarHeight), base + ImVec2(kShellSize.x, kToolbarHeight), col_border);

            const ImVec2 chip = base + ImVec2(169.f, 14.f);
            ImGui::PushID("save_chip");
            const bool chip_clicked = hit("##chip", chip, ImVec2(166.f, 30.f));
            const ImGuiID chip_id = ImGui::GetID("##chip");
            const float chip_hover = motion(chip_id ^ 0x2c17u, ImGui::IsItemHovered() ? 1.f : 0.f, 20.f);
            ImGui::PopID();

            if (chip_clicked) {
                cfg::save("config");
                g.saved_at = ImGui::GetTime();
            }

            d->AddRectFilled(chip, chip + ImVec2(166.f, 30.f), mix(col_control, col_control_hover, chip_hover), 6.f);
            d->AddRect(chip, chip + ImVec2(166.f, 30.f), mix(col_border, accent(), chip_hover), 6.f);
            text_y(d, chip.x + 12.f, chip.y, 30.f, col_text_muted, ico(icon_save), kTextIcon);
            const bool just_saved = ImGui::GetTime() - g.saved_at < 1.2;
            text_y(d, chip.x + 38.f, chip.y, 30.f, just_saved ? col_ok : col_text, just_saved ? "Config saved" : "NeverLuck 1.0", kTextControl);
            text_y(d, chip.x + 146.f, chip.y, 30.f, col_text_faint, ico(icon_chevron), kTextIcon);

            text_y(d, base.x + 348.f, base.y + 14.f, 30.f, col_text, page_name(g.page), kTextTitle, font_bold);

            char fps[32]{};
            snprintf(fps, sizeof(fps), "%.0f FPS", ImGui::GetIO().Framerate);
            text_right(d, base.x + 700.f, base.y + 14.f, 30.f, col_text_faint, fps, kTextSmall);

            ImGui::SetCursorScreenPos(base + ImVec2(560.f, 0.f));
            ImGui::InvisibleButton("##drag", ImVec2(130.f, kToolbarHeight));
            if (ImGui::IsItemActive())
                g.pos += ImGui::GetIO().MouseDelta;
            if (ImGui::IsItemHovered())
                ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);

            for (int i = 0; i < 2; ++i)
                for (int j = 0; j < 3; ++j)
                    d->AddCircleFilled(base + ImVec2(716.f + i * 5.f, 24.f + j * 5.f), 1.f, col_text_faint);
        }

        // ---------------------------------------------------------------------
        // key capture
        // ---------------------------------------------------------------------
        void capture_key() {
            if (!g.listening_key)
                return;

            for (int vk = 0x01; vk < 256; ++vk) {
                if (vk == VK_INSERT || vk == VK_F2)
                    continue;

                if (!util::input::get(vk).pressed())
                    continue;

                if (vk == VK_ESCAPE)
                    *g.listening_key = 0;
                else
                    *g.listening_key = vk;

                g.listening_key = nullptr;
                break;
            }
        }
    } // namespace

    // -------------------------------------------------------------------------
    // public api
    // -------------------------------------------------------------------------
    void render() {
        if (!opened)
            return;

        const ImVec2 display = ImGui::GetIO().DisplaySize;
        if (display.x < 32.f || display.y < 32.f)
            return;

        if (!g.pos_ready) {
            g.pos = ImVec2((display.x - kShellSize.x) * 0.5f, (display.y - kShellSize.y) * 0.5f);
            g.pos_ready = true;
        }

        g.pos.x = ImClamp(g.pos.x, 0.f, ImMax(0.f, display.x - kShellSize.x));
        g.pos.y = ImClamp(g.pos.y, 0.f, ImMax(0.f, display.y - kShellSize.y));

        capture_key();

        ImGui::SetNextWindowPos(g.pos, ImGuiCond_Always);
        ImGui::SetNextWindowSize(kShellSize, ImGuiCond_Always);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.f, 0.f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);
        ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(0, 0, 0, 0));

        const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings |
                                       ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoBringToFrontOnFocus |
                                       ImGuiWindowFlags_NoBackground;

        if (ImGui::Begin("##neverluck", nullptr, flags)) {
            const ImVec2 b = ImGui::GetWindowPos();
            ImDrawList* d = ImGui::GetWindowDrawList();
            const int shell_first = d->VtxBuffer.Size;

            d->AddRectFilled(b, b + kShellSize, col_shell, 14.f);
            sidebar(d, b);
            toolbar(d, b);
            d->AddRect(b, b + kShellSize, col_border, 14.f);

            const int content_first = d->VtxBuffer.Size;

            switch (g.page) {
            case page_t::movement: page_movement(d, b); break;
            case page_t::portals: page_portals(d, b); break;
            case page_t::visuals: page_visuals(d, b); break;
            case page_t::misc: page_misc(d, b); break;
            case page_t::boost: page_boost(d, b); break;
            case page_t::config: page_config(d, b); break;
            default: break;
            }

            const float dt = ImGui::GetIO().DeltaTime;
            g.page_mix = ImLerp(g.page_mix, 1.f, 1.f - std::exp(-15.f * dt));
            const float page_ease = 1.f - std::pow(1.f - ImSaturate(g.page_mix), 3.f);
            for (int i = content_first; i < d->VtxBuffer.Size; ++i) {
                ImDrawVert& v = d->VtxBuffer[i];
                v.pos += ImVec2(9.f * (1.f - page_ease), 0.f);
                const ImU32 alpha = (v.col >> IM_COL32_A_SHIFT) & 255u;
                v.col = (v.col & 0x00ffffffu) | (static_cast<ImU32>(alpha * page_ease) << IM_COL32_A_SHIFT);
            }

            if (g.reveal < 1.f) {
                g.reveal = ImLerp(g.reveal, 1.f, 1.f - std::exp(-14.f * dt));
                if (g.reveal > 0.999f)
                    g.reveal = 1.f;

                const float reveal_ease = 1.f - std::pow(1.f - ImSaturate(g.reveal), 4.f);
                const float scale = ImLerp(0.985f, 1.f, reveal_ease);
                const ImVec2 pivot = b + kShellSize * 0.5f;

                for (int i = shell_first; i < d->VtxBuffer.Size; ++i) {
                    ImDrawVert& v = d->VtxBuffer[i];
                    v.pos = pivot + (v.pos - pivot) * scale + ImVec2(0.f, (1.f - reveal_ease) * 8.f);
                    const ImU32 alpha = (v.col >> IM_COL32_A_SHIFT) & 255u;
                    v.col = (v.col & 0x00ffffffu) | (static_cast<ImU32>(alpha * reveal_ease) << IM_COL32_A_SHIFT);
                }
            }
        }

        ImGui::End();
        ImGui::PopStyleColor();
        ImGui::PopStyleVar(2);
    }

    void toggle() {
        bool pressed = false;
        for (auto vk : {VK_INSERT, VK_F2}) {
            pressed |= util::input::get(vk).pressed();
            if (pressed)
                break;
        }

        if (!pressed)
            return;

        opened ^= true;
        g.listening_key = nullptr;

        if (opened) {
            g.reveal = 0.f;
            util::game::lock_cursor();
        } else {
            util::game::unlock_cursor();
        }
    }

    void setup() {
        ImGuiIO& io = ImGui::GetIO();
        io.LogFilename = nullptr;
        io.IniFilename = nullptr;
        io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;

        ImGui::StyleColorsDark();

        ImGuiStyle& style = ImGui::GetStyle();
        style.WindowRounding = 14.f;
        style.ChildRounding = 10.f;
        style.FrameRounding = 6.f;
        style.PopupRounding = 10.f;
        style.GrabRounding = 6.f;
        style.ScrollbarRounding = 6.f;
        style.WindowPadding = ImVec2(0.f, 0.f);
        style.FramePadding = ImVec2(8.f, 4.f);
        style.ItemSpacing = ImVec2(8.f, 6.f);

        style.Colors[ImGuiCol_WindowBg] = ImVec4(0.051f, 0.059f, 0.086f, 0.98f);
        style.Colors[ImGuiCol_PopupBg] = ImVec4(0.078f, 0.078f, 0.113f, 0.98f);
        style.Colors[ImGuiCol_Border] = ImVec4(0.125f, 0.137f, 0.180f, 1.f);
        style.Colors[ImGuiCol_Text] = ImVec4(0.851f, 0.859f, 0.886f, 1.f);
        style.Colors[ImGuiCol_TextDisabled] = ImVec4(0.369f, 0.388f, 0.439f, 1.f);
        style.Colors[ImGuiCol_FrameBg] = ImVec4(0.094f, 0.106f, 0.145f, 1.f);
        style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.122f, 0.149f, 0.212f, 1.f);
        style.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.153f, 0.184f, 0.259f, 1.f);
        style.Colors[ImGuiCol_TitleBg] = ImVec4(0.051f, 0.059f, 0.086f, 1.f);
        style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.051f, 0.059f, 0.086f, 1.f);
        style.Colors[ImGuiCol_Button] = ImVec4(0.094f, 0.106f, 0.145f, 1.f);
        style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.122f, 0.149f, 0.212f, 1.f);
        style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.153f, 0.184f, 0.259f, 1.f);
        style.Colors[ImGuiCol_Header] = ImVec4(0.29f, 0.49f, 1.f, 0.22f);
        style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.29f, 0.49f, 1.f, 0.32f);
        style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.29f, 0.49f, 1.f, 0.42f);
        style.Colors[ImGuiCol_SliderGrab] = ImVec4(0.29f, 0.49f, 1.f, 1.f);
        style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.40f, 0.64f, 1.f, 1.f);
        style.Colors[ImGuiCol_CheckMark] = ImVec4(0.29f, 0.49f, 1.f, 1.f);
        style.Colors[ImGuiCol_Separator] = ImVec4(0.110f, 0.122f, 0.157f, 1.f);

        load_fonts();

        if (opts::airacceleration_fix)
            features::misc::airacceleration_fix();
        features::misc::apply_acceleration();
    }
} // namespace hack::menu
