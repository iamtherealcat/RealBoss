#pragma once
#include "../widgets/draw.hpp"
#include <cctype>
#include <deque>
#include <map>
#include <sstream>
namespace studio {
using Labels = std::vector<std::string>;
inline Labels split(const std::string &s) {
    std::istringstream f(s);
    std::string a;
    Labels r;
    while (std::getline(f, a, '|'))
        r.push_back(a);
    return r;
}
inline std::string lower(std::string a) {
    for (char &c : a)
        c = char(std::tolower((unsigned char)c));
    return a;
}
struct Screen : Surface {
    int page = 5, tab = 0, token = 0, clicked = 0, bind = 0;
    std::map<int, float> values, weights, hovers;
    std::map<int, C> colors;
    std::map<int, std::string> keys;
    float scroll[8]{}, goal[8]{}, enter = 1, night = 0, ttl = 0, flash = 0;
    bool modal = false;
    int popup = 0, kind = 0;
    float px = 0, py = 0, pw = 0, reveal = 0, hue = .96f;
    Labels items;
    char search[120]{};
    std::string toast;
    Screen(Fonts f) : Surface(f) {
        x = floorf((W - panelW) * .5f);
        y = floorf((H - panelH) * .5f);
        setup();
    }
    void setup();
    void draw();
    void home() {
        x = floorf((W - panelW) * .5f);
        y = floorf((H - panelH) * .5f);
        scale = 1;
        select(5, 0);
    }
    void escape() {
        if (popup || bind) {
            popup = bind = 0;
        } else
            close = true;
    }
    void feedback(std::string s) {
        toast = std::move(s);
        ttl = 1.36f;
    }
    float &val(int id, float initial = 0) { return values.try_emplace(id, initial).first->second; }
    float ease(int id, float target, float speed = 19) {
        auto &v = weights.try_emplace(id, target).first->second;
        return chase(v, target, speed);
    }
    float warmth(int id, bool on) { return chase(hovers[id], float(on), 20); }
    void select(int p, int t) {
        if (page != p || tab != t) {
            enter = 0;
            search[0] = 0;
            for (int j = 0; j < 8; j++)
                goal[j] = scroll[j] = 0;
        }
        page = p;
        tab = t;
        popup = bind = held = 0;
    }
    void start() {
        move(panelW, panelH);
        x = roundf(x);
        y = roundf(y);
        region(x, y, panelW, panelH);
        ttl = std::max(0.f, ttl - dt);
        flash *= expf(-dt * 7);
        enter = std::min(1.f, enter + dt * 6.4f);
        modal = popup != 0;
        can = !modal;
        if (bind) {
            can = false;
            for (int k = ImGuiKey_NamedKey_BEGIN; k < ImGuiKey_NamedKey_END; k++)
                if (ImGui::IsKeyPressed((ImGuiKey)k, false) && k != ImGuiKey_MouseLeft) {
                    keys[bind] = (k == ImGuiKey_Delete || k == ImGuiKey_Backspace)
                                     ? "None"
                                     : ImGui::GetKeyName((ImGuiKey)k);
                    feedback("Key  /  " + keys[bind]);
                    bind = 0;
                    break;
                }
            if (press) {
                bind = 0;
                press = false;
            }
        }
    }
    void drag(float a, float b, float w, float h) { tap(a, b, w, h, 1); }
    float pane(int slot, float a, float b, float w, float h, float total, C bar, float pitch = 42) {
        float range = std::max(0.f, total - h);
        auto &io = ImGui::GetIO();
        if (hot(a, b, w, h) && !io.KeyCtrl)
            goal[slot] -= io.MouseWheel * pitch * 2.35f;
        if (range > 1) {
            float th = std::max(22.f, h * h / total);
            tap(a + w - 7, b, 7, h, 30000 + slot);
            if (held == 30000 + slot)
                goal[slot] = (mouse.y - b - th * .5f) / (h - th) * range;
            rect(a + w - 4, b + sat(scroll[slot] / range) * (h - th), 3, th, bar, 2);
        }
        goal[slot] = std::clamp(goal[slot], 0.f, range);
        chase(scroll[slot], goal[slot], 16);
        clip(a, b, w, h);
        return b - roundf(scroll[slot]);
    }
    void open(int id, int type, float a, float b, float w, std::string opts = "") {
        popup = id;
        kind = type;
        items = split(opts);
        reveal = 0;
        pw = w;
        px = std::clamp(a, x + 4, x + panelW - w - 4);
        float h = type == 1 ? 192 : float(items.size()) * 30 + 10;
        py = b + h > y + panelH - 6 ? std::max(y + 5, b - h - 32) : b;
        if (kind == 1) {
            ImVec4 c = ImGui::ColorConvertU32ToFloat4(colors[id]);
            float s, v;
            ImGui::ColorConvertRGBtoHSV(c.x, c.y, c.z, hue, s, v);
        }
    }
    void key(int id, float a, float b, float w, float h, C ink, C bg, bool glyph = false) {
        auto s = bind == id ? "..." : keys.count(id) ? keys[id] : "None";
        rect(a, b, w, h, mix(bg, fade(accent, .55f), warmth(60000 + id, hot(a, b, w, h))), h * .38f);
        if (glyph && bind != id && !keys.count(id))
            icon(a + w * .5f, b + h * .5f, 0xf11c, 11, ink);
        else {
            text(a + w * .5f, b + h * .5f, s, std::min(11.f, 11 * (w - 4) / std::max(1.f, width(s, 11))), ink,
                 .5f);
        }
        if (tap(a, b, w, h))
            bind = id;
    }
    void checkmark(float a, float b, float f, C c, float r = 1) {
        if (f < .01f)
            return;
        line(a - 5 * r, b, a + (-5 + 3.4f * sat(f * 2)) * r, b + 3.5f * sat(f * 2) * r, c, 1.9f * r);
        if (f > .5f)
            line(a - 1.6f * r, b + 3.5f * r, a + (-1.6f + 7 * sat(f * 2 - 1)) * r,
                 b + (3.5f - 7 * sat(f * 2 - 1)) * r, c, 1.9f * r);
    }
    void slider(int id, float a, float b, float w, float &v, float limit, float step = 1) {
        tap(a - 4, b - 10, w + 8, 20, 1000 + id);
        if (held == 1000 + id)
            v = std::clamp(roundf(sat((mouse.x - a) / w) * limit / step) * step, 0.f, limit);
    }
    void finish() {
        alpha = 1;
        can = true;
        if (popup) {
            chase(reveal, 1, 25);
            float h = kind == 1 ? 192 : float(items.size()) * 30 + 10;
            if (press && !over(px, py, pw, h)) {
                popup = 0;
                press = false;
                return;
            }
            shade(px, py, pw, h, 9, .56f);
            clip(px, py, pw, h * reveal);
            C fg = light ? rgb(0x171820) : white;
            rect(px, py, pw, h, light ? rgb(0xe4e4e9) : rgb(0x1c1d22), 8);
            edge(px, py, pw, h, fade(fg, .14f), 8);
            if (kind == 1) {
                float a = px + 10, b = py + 10, w = pw - 40;
                C tint = ImGui::ColorConvertFloat4ToU32(ImColor::HSV(hue, 1, 1));
                dl->AddRectFilledMultiColor({a, b}, {a + w, b + 142}, white, tint, tint, white);
                gradient(a, b, w, 142, 0u, black);
                for (int j = 0; j < 48; j++)
                    gradient(a + w + 9, b + j * 3, 11, 3, ImColor::HSV(j / 48.f, 1, 1),
                             ImColor::HSV((j + 1) / 48.f, 1, 1));
                ImVec4 c = ImGui::ColorConvertU32ToFloat4(colors[popup]);
                float v, s, q;
                ImGui::ColorConvertRGBtoHSV(c.x, c.y, c.z, q, s, v);
                tap(a, b, w, 142, 77001);
                tap(a + w + 7, b, 16, 144, 77002);
                if (held == 77001) {
                    s = sat((mouse.x - a) / w);
                    v = 1 - sat((mouse.y - b) / 142);
                }
                if (held == 77002)
                    hue = sat((mouse.y - b) / 144);
                colors[popup] = ImColor::HSV(hue, s, v);
                ring(a + s * w, b + (1 - v) * 142, 5, white, 1.5f);
                rect(a + w + 7, b + 142 * hue - 1, 15, 3, white, 2);
                char hex[18];
                snprintf(hex, 18, "#%02X%02X%02X", colors[popup] & 255, (colors[popup] >> 8) & 255,
                         (colors[popup] >> 16) & 255);
                dot(a + 7, b + 162, 7, colors[popup]);
                text(a + 24, b + 162, hex, 12, fg);
                text(px + pw - 12, b + 162, "Done", 12, fg, 1);
                if (tap(px + pw - 60, b + 148, 60, 30))
                    popup = 0;
            } else
                for (int i = 0; i < int(items.size()); i++) {
                    float b = py + 5 + i * 30;
                    bool on = int(val(popup)) == i;
                    if (hot(px, b, pw, 30) || on)
                        rect(px + 5, b, pw - 10, 29, fade(accent, on ? .34f : .16f), 5);
                    text(px + 14, b + 15, items[i], 12, fg);
                    if (on)
                        checkmark(px + pw - 18, b + 15, 1, accent);
                    if (tap(px, b, pw, 30)) {
                        val(popup) = float(i);
                        popup = 0;
                        break;
                    }
                }
            pop();
        }
        if (ttl > 0) {
            float a = std::min(sat(ttl * 6), sat((1.36f - ttl) * 12));
            float w = width(toast, 12) + 46, b = y + panelH - 51 + (1 - a) * 10;
            float left = x + (panelW - w) * .5f;
            rect(left, b, w, 34, fade(rgb(0x15151b), a * .98f), 8);
            edge(left, b, w, 34, fade(accent, a * .5f), 8);
            dot(left + 15, b + 17, 3, fade(accent, a));
            text(left + 28, b + 17, toast, 12, fade(white, a));
        }
    }
    bool login = false, expanded = false;
    float signing = 0, tier = 0;
    int card = 0, shift = 0;
    struct Trace {
        V pos;
        float stamp;
    };
    std::deque<Trace> trail;
    float shelfAge = 0, display = 0;
    int viewed = -1;
    bool inGallery = false;
    void portrait(float x, float y, int j, float scale, float reveal);
    void winter(float a, float b, float w, float h, bool compact);
    void sparkle(float a, float b, float w, float h);
    void cursor();
    void library(float a, float b);
    void preview(float a, float b);
};
} // namespace studio
