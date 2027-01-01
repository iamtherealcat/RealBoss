#pragma once
#include "imgui.h"
namespace studio {
constexpr int W = 1920, H = 1080;
constexpr float panelW=650,panelH=498;
constexpr wchar_t title[] = L"RealBoss";
struct Effect {
    ImTextureID frost{};
    void *frostData{};
    ImDrawCallback capture{};
    float ux = 1.f / W, uy = 1.f / H, dx = 0, dy = 0;
    ImTextureID material{}, art[5]{};
};
} // namespace studio
