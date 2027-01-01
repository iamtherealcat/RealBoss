#include "settings/camera.hpp"
#include "headers/render.hpp"
#include "headers/screen.hpp"
#include <memory>

#include "headers/material.hpp"

#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <windows.h>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);
namespace {
using namespace studio;

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (ImGui::GetCurrentContext() && ImGui_ImplWin32_WndProcHandler(hwnd, msg, wp, lp))
        return 1;
    if (msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

Fonts LoadFonts(HINSTANCE instance) {
    Fonts fonts{};
    auto *atlas = ImGui::GetIO().Fonts;
    static const ImWchar symbols[]{0xf000, 0xf8ff, 0};
    constexpr float sizes[] = {18, 18, 18, 30, 19, 16};
    for (int i = 0; i < 6; ++i) {
        HRSRC info = FindResourceW(instance, MAKEINTRESOURCEW(101 + i), RT_RCDATA);
        if (!info)
            return {};
        const auto size = SizeofResource(instance, info);
        auto *bytes = LockResource(LoadResource(instance, info));
        if (!bytes)
            return {};
        ImFontConfig cfg;
        cfg.FontDataOwnedByAtlas = false;
        cfg.OversampleH = 2;
        cfg.PixelSnapH = false;
        cfg.OversampleV = 2;
        cfg.RasterizerMultiply = i == 3 ? 1.f : 1.06f;
        fonts[i] = atlas->AddFontFromMemoryTTF(bytes, static_cast<int>(size), sizes[i], &cfg,
                                               i == 4 ? symbols : atlas->GetGlyphRangesCyrillic());
    }
    return fonts;
}

} // namespace

#include "tests/replay.hpp"
#include "headers/frost.hpp"
#include <sstream>
namespace {
using namespace studio;
using namespace std::filesystem;
static void regions(HWND hwnd, const Screen &ui, float sx, float sy, float tx, float ty) {
    static std::vector<std::array<int, 4>> last;
    std::vector<std::array<int, 4>> next;
    for (auto a : ui.areas)
        next.push_back({int(a.x * sx + tx) - 1, int(a.y * sy + ty) - 1, int((a.x + a.w) * sx + tx) + 2,
                        int((a.y + a.h) * sy + ty) + 2});
    if (next.empty())
        next.push_back({0, 0, 1, 1});
    if (next == last)
        return;
    HRGN all = CreateRectRgn(0, 0, 0, 0);
    for (auto a : next) {
        auto rr = CreateRectRgn(a[0], a[1], a[2], a[3]);
        CombineRgn(all, all, rr, RGN_OR);
        DeleteObject(rr);
    }
    if (!SetWindowRgn(hwnd, all, TRUE))
        DeleteObject(all);
    else
        last = next;
}
int run(HINSTANCE instance, std::wstring_view mode) {

    const bool stream = mode == L"--tour-rgba";
    bool cap = stream || mode == L"--capture", ref = mode == L"--compare", smoke = mode == L"--smoke",
         test = mode == L"--input-test", window = mode == L"--window-test";
    bool tourTest = mode == L"--tour-test";
    bool offline = cap || ref || smoke || test || window || tourTest;
    ImGui_ImplWin32_EnableDpiAwareness();
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = title;
    if (!RegisterClassExW(&wc))
        return 1;
    RECT desk{0, 0, W, H};
    if (!offline)
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &desk, 0);
    int w = desk.right - desk.left, h = desk.bottom - desk.top;
    HWND hwnd = CreateWindowExW(offline && !window ? 0 : WS_EX_NOREDIRECTIONBITMAP, title, title,
                                WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU, desk.left, desk.top, w, h, nullptr,
                                nullptr, instance, nullptr);
    if (!hwnd)
        return 2;
    dx11::Render render;
    if (!render.Init(hwnd, !offline || window))
        return 3;
    ImGui::CreateContext();
    auto &io = ImGui::GetIO();
    io.IniFilename = io.LogFilename = nullptr;
    io.ConfigInputTrickleEventQueue = false;
    auto fonts = LoadFonts(instance);
    for (auto f : fonts)
        if (!f)
            return 4;
    if (!ImGui_ImplWin32_Init(hwnd) || !ImGui_ImplDX11_Init(render.device.Get(), render.context.Get()))
        return 5;
    Screen primary(fonts);
    dx11::Frost frost;
    if (!frost.setup(render, primary.effect))
        return 19;

    dx11::Material material;
    if (false && !material.setup(render, primary.effect, instance))
        return 7;
    std::ifstream recording;
    std::string row;
    if (ref) {
        recording.open("work/measurements/motion.csv");
        if (!getline(recording, row))
            return 8;
    }
    if (cap)
        create_directories("work/previews");
    float last = -1;
    float camera = 0, space = 0;
    int i = 0;
    // F3 runs a private view state. None of the example edits carry back into the editor.
    std::unique_ptr<Screen> playback;
    bool requestTour = mode == L"--tour" || tourTest;
    float elapsed = 0;
    for (; !primary.close; ++i) {
        MSG msg{};
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT)
                primary.close = true;
            if (!offline && msg.message == WM_KEYDOWN &&
                (msg.wParam == VK_F3 || (playback && msg.wParam == VK_ESCAPE))) {
                if (!(msg.lParam & (1L << 30)))
                    requestTour = !requestTour;
                continue;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (primary.close)
            break;
        if (!offline && IsIconic(hwnd)) {
            WaitMessage();
            continue;
        }
        if (!offline && !render.Wait())
            return 10;
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        if (tourTest)
            io.DeltaTime = .05f;
        if (requestTour && !playback) {
            playback = std::make_unique<Screen>(fonts);
            playback->effect = primary.effect;
            elapsed = 0;
            primary.held = 0;
        }
        float playbackTime = tests::tourStamp(elapsed);
        if (playback && (!requestTour || playbackTime >= tests::tourEnd)) {
            playback.reset();
            requestTour = false;
            camera = space = 0;
            io.ClearInputKeys();
            io.ClearInputMouse();
            if (tourTest)
                break;
        }
        Screen &ui = playback ? *playback : primary;
        float sc = (offline ? 1.f : std::min(w / 1920.f, h / 1030.f)) * ui.scale;
        float tx = (w - W * sc) * .5f, ty = (h - H * sc) * .5f;
        io.DisplaySize = V(W, H);
        io.DisplayFramebufferScale = V(1, 1);
        bool snapshot = false;
        if (playback) {
            io.ClearEventsQueue();
            io.ClearInputKeys();
            io.ClearInputMouse();
            io.AddFocusEvent(true);
            tests::match(ui, playbackTime, io);
            elapsed += std::min(.06f, io.DeltaTime);
        } else if (offline) {
            io.DeltaTime = 1.f / 60;
            io.ClearEventsQueue();
            io.AddFocusEvent(true);
            if (ref) {
                if (!getline(recording, row))
                    break;
                float t = std::stof(row.substr(row.find(',') + 1));
                io.DeltaTime = (last < 0 ? 1 / 60.f : std::max(.001f, t - last));
                last = t;
                tests::reference(ui, t, io);
            } else if (smoke || window) {
                if (i > 6)
                    break;
            } else if (test) {
                if (i > tests::end)
                    break;
                tests::route(ui, io, i);
            } else if (cap) {
                if (i >= int(tests::duration * 60))
                    break;
                float t = tests::begin + i / 60.f;
                tests::match(ui, t, io);
                snapshot = stream || tests::snapshot(i);
            }
        }
        float tilt = 0, roll = 0;
        if (!offline && !playback) {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            float ax = (pt.x - tx) / sc - 960, ay = (pt.y - ty) / sc - 540;
            float u = (ax + ay * roll) / (1 + roll * roll - (ax + ay * roll) * tilt / 960);
            float v = ay * (1 + u * tilt / 960) - u * roll;
            io.AddMousePosEvent(960 + u, 540 + v);
        }
        auto project = [&](V pt) {
            float u = pt.x - 960, v = pt.y - 540;
            float f = sc / (1 + u * tilt / 960);
            return V(tx + 960 * sc + f * (u - v * roll), ty + 540 * sc + f * (v + u * roll));
        };
        ImGui::NewFrame();
        if (!offline) {
            if (ImGui::IsKeyPressed(ImGuiKey_F2, false))
                ui.stage = !ui.stage;
            if (ImGui::IsKeyPressed(ImGuiKey_F11, false))
                ui.scale = 1;
            if (io.KeyCtrl && io.MouseWheel)
                ui.scale = std::clamp(ui.scale + .05f * io.MouseWheel, .65f, 1.14f);
            if (ImGui::IsKeyPressed(ImGuiKey_F1, false))
                ui.home();
            if (!io.WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Escape, false))
                ui.escape();
        }
        ui.effect.ux = sc / w;
        ui.effect.uy = sc / h;
        ui.effect.dx = tx / w;
        ui.effect.dy = ty / h;
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize({W, H});
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
        ImGui::Begin(playback ? "##playback" : "##studio", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBackground |
                         ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
        ui.init();
        ui.materialVisible = false;
        ui.draw();
        ImGui::End();
        ImGui::PopStyleVar(2);
        ImGui::Render();
        if (ui.mini && !offline) {
            ShowWindow(hwnd, SW_MINIMIZE);
            ui.mini = false;
        }
        if (!offline || window)
            regions(hwnd, ui, sc, sc, tx, ty);
        auto data = ImGui::GetDrawData();
        data->DisplaySize = V(float(w), float(h));
        if (sc != 1 || tx != 0 || ty != 0 || camera > 0) {
            for (auto list : data->CmdLists) {
                for (auto &v : list->VtxBuffer)
                    v.pos = project(v.pos);
                for (auto &c : list->CmdBuffer) {
                    auto &q = c.ClipRect;
                    V a = project({q.x, q.y}), b = project({q.z, q.y}), d = project({q.x, q.w}),
                      e = project({q.z, q.w});
                    q = {std::min({a.x, b.x, d.x, e.x}), std::min({a.y, b.y, d.y, e.y}),
                         std::max({a.x, b.x, d.x, e.x}), std::max({a.y, b.y, d.y, e.y})};
                }
            }
        }
        if (!std::isfinite(ui.x) || !std::isfinite(ui.y) || data->TotalVtxCount < 10)
            return 18;
        if (cap && !snapshot)
            continue;
        if (ui.materialVisible)
            material.draw(render, ui.time);
        render.Draw();
        if (stream) {
            // Fixed virtual viewport, only the swap chain of this application.
            DWORD written = 0;
            if (!render.Read(0, 0, w, h) ||
                !WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), render.pixels.data(), DWORD(render.pixels.size()),
                           &written, nullptr) ||
                written != render.pixels.size())
                return 21;
        } else if (cap) {
            if (!render.Capture(0, 0, w, h, path("work/previews") / (std::to_string(i) + ".png")))
                return 12;
        } else if (ref) {
            if (!render.Capture(0, 0, w, h))
                return 13;
        } else if (!offline || window) {
            if (!render.Present())
                return 16;
            if (!i && !window)
                ShowWindow(hwnd, SW_SHOW);
        }
    }
    if (test && (!tests::check(primary) || !tests::movementTest()))
        return 17;
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    DestroyWindow(hwnd);
    UnregisterClassW(title, instance);
    return 0;
}
} // namespace
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR args, int) {
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)))
        return 20;
    int status = run(instance, args);
    CoUninitialize();
    return status;
}
