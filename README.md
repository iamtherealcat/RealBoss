# Real Boss

![Real Boss](docs/preview.png)

Snow, a custom cursor trail and a blue accent animate the dashboard. Select the eye icon and **Texture Changer** to browse the illustrated cards. **F4** switches between the compact and expanded navigation. The logo opens a local sign-in animation with a fixed sample label. No credentials are requested.

| Welcome | Presets | Layers | Colors |
| --- | --- | --- | --- |
| ![Welcome](docs/welcome.png) | ![Presets](docs/presets.png) | ![Layers](docs/layers.png) | ![Colors](docs/colors.png) |

This standalone Dear ImGui project runs offline. All values and actions are local to the interface. It does not communicate with a game, an emulator or an account service.

## Controls

Use **F3** for a 15-second tour. **F3** or **Esc** returns to the previous view. **F1** recenters the panel. **F2** toggles the background. **Ctrl + mouse wheel** changes the scale and **F11** resets it. **Alt + F4** closes the window.

## Build on Windows

1. Install Visual Studio 2026 with Desktop development with C++, v145 and a Windows SDK.
2. Open [RealBoss.sln](RealBoss.sln), select Release and x64, then build.
3. Run **bin/Release/RealBoss.exe**. The project embeds the required fonts and icons as resources.

Use `.\build.ps1 -Test` to build and check rendering, input, window creation and playback.

[Interface](framework/gui.cpp) · [Widgets](framework/widgets) · [Windows host](framework/main.cpp) · [Resources](framework/data/assets.rc) · [Build options](framework/settings/Project.props)

[Design reference](https://www.youtube.com/watch?v=PO6LGXoLteg) · [Code Engine](https://discord.gg/f2JN3Uxuhp) · [Third-party notices](LICENSES.md)
