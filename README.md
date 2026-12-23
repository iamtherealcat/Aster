# Aster

![Code Engine showcase](docs/preview.jpg)

Rearrange a two-column dashboard, pin frequently used switches and watch a new color scheme spread outward from the center.

This standalone Dear ImGui interface runs locally on Windows. The controls only change the interface and sample data.

## Try it

1. Drag a card to reorder it. Pull the sidebar or tab strip away from the window and dock it on another side.
2. Use a card’s gear to open its settings. Adjust the slider there, then choose **Pin**. The key and slider shown on the card are readouts.
3. Open **Appearance** with the moon icon and try the nine color schemes. **Insert** minimizes the window. Restore it from the taskbar.

## Build on Windows

Install **Visual Studio 2026** with **Desktop development with C++**, the x64 MSVC toolchain, and a Windows SDK. The project uses C++20 and DirectX 11.

Open [Aster.sln](Aster.sln), select **Release | x64** and press **Ctrl+F5**. The build writes to `bin/Release/Aster.exe`.

To run the optional offline check, open PowerShell 7 in the repository root.

```powershell
.\build.ps1 -Test
```

Start reading the code in [framework/gui.cpp](framework/gui.cpp).

## Source layout

- [framework/gui.cpp](framework/gui.cpp) contains the main interface implementation. [framework/main.cpp](framework/main.cpp) hosts the Win32 application.
- [Widgets](framework/widgets) and [helpers](framework/helpers) implement the controls and drawing utilities. [Headers](framework/headers) expose their interfaces.
- [Data](framework/data) holds the resources. [Settings](framework/settings) includes the Visual Studio property sheet.
- [Dear ImGui](thirdparty/imgui) ships with its [license](thirdparty/imgui/LICENSE.txt).

## Design reference and rights

Interface recreated by Code Engine from [Lyapos Designer’s showcase](https://www.youtube.com/watch?v=_HJwISqhVFc).

This unofficial study grants no rights to the reference, artwork or trademarks. Check the separate license terms for Dear ImGui, fonts and other dependencies before redistribution.


The [Inter license](framework/data/fonts/Inter-OFL.txt) is included. Fonts are embedded into the executable at build time.
