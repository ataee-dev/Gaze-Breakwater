# Gaze Breakwater · Caldera

**Copper Quay** is a destructible waterfront district built in [Gaze Engine](https://github.com/ataee-dev/Gaze-engine/tree/da76dd851d683578c55fe6e104fdbb60fc80ead0). Aim at the clock tower across the intersection, fire, then press **2** to watch the façade lose its supports in slow motion.

**[Watch the 9-second gameplay clip with sound](https://raw.githubusercontent.com/ataee-dev/Gaze-Breakwater/main/media/Caldera.mp4)** · [Video file](media/Caldera.mp4) · [Full HD screenshot](media/intact.png)

[![First-person shot and structural collapse in Copper Quay](media/preview.gif)](media/Caldera.mp4)

| Waterfront | Launcher |
|---|---|
| ![Boulevard before impact](media/intact.png) | ![Muzzle flash](media/checked.png) |
| **Impact replay** | **Crane camera** |
| ![Collapse at the distillery](media/impact.png) | ![Aerial view of the district](media/wideFinal.png) |

## Run from the repository root

Use CMake 3.20+, a C++20 compiler and OpenGL 4.5. Linux x86-64 includes GLFW. The Windows build fetches GLFW during configuration.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
```

On Linux run `./build/GazeEngine`. With Visual Studio on Windows run `.\build\Release\GazeEngine.exe`. Launch from the repository root so the player can find the scene and shaders.

| Input | Action |
|---|---|
| WASD / Shift | Move / sprint |
| Mouse / left click | Aim / fire |
| 1 / 2 / 3 | First person / last impact / wide orbit |
| R / Esc | Rebuild city / exit |

The default is 1920 × 1080. Try `--quality medium --size 1280 720` on slower hardware. Each dimension supports up to 8192 pixels. The clip was rendered offline at 20 fps and does not measure live performance.

## Scene and simulation

[Caldera.gaze](studio/projects/Caldera.gaze) defines three cameras. [Caldera.lua](studio/scripts/Caldera.lua) generates streets, shopfronts, vehicles, palms, copper stills and the launcher. The [native player](src/Procedural.hpp) uses Gaze’s Jolt world at 120 Hz, with 224 dynamic wreckage slots and up to 1,400 settled fragments. The foundation and distant scenery remain fixed. The [sound callback](src/ProceduralSound.hpp) synthesizes launch and impact sounds. The media folder is only for the gallery.

For a headless Linux capture of the first impact, run

```sh
./build/GazeEngine --fire-at 0 --seconds 3 --view 2 --capture impact.png
```

## راهنمای فارسی

از پوشهٔ اصلی پروژه بازی را اجرا کنید. با ماوس نشانه بگیرید و با کلیک چپ به ستون‌های ساختمان شلیک کنید. کلید ۲ بازپخش برخورد را نمایش می‌دهد. با ۱ به نمای اول‌شخص برگردید، با ۳ شهر را از بالا ببینید و با R شهر را بازسازی کنید.

[Engine and dependency notices](LICENSES.txt)
