# Gaze projects

**[Five playable projects and video gallery](projects)** · [Windows downloads](https://raw.githubusercontent.com/ataee-dev/Gaze-Breakwater/refs/tags/downloads-0.6/Games-windows-x64.zip) · [Linux downloads](https://raw.githubusercontent.com/ataee-dev/Gaze-Breakwater/refs/tags/downloads-0.6/Games-linux-x64.zip) · [Gaze engine and Studio](https://github.com/ataee-dev/Gaze-engine/releases/tag/v0.6.0-preview)

[![Coastal Skies](projects/images/CoastalSkies/menu.jpg)](projects)

[Flight video](https://raw.githubusercontent.com/ataee-dev/Gaze-Breakwater/refs/tags/downloads-0.6/Coastal-Skies.mp4) · [All downloads](https://github.com/ataee-dev/Gaze-Breakwater/releases/tag/games-0.6-preview)

# Gaze Breakwater · Aurelia

**Strada del Lago** is a 2.66 km mountain highway in Gaze Engine. Drive the open-top Ferrari 458 through traffic along the lakeshore as the last sunlight reaches the road. Switch to the hood camera for a close view of the wet surface or let the orbit camera circle the car.

[![Aurelia in chase view at sunset](media/Aurelia/Chase.png)](media/Aurelia/Chase.png)

| Orbit | Hood |
|---|---|
| [![Front three-quarter view](media/Aurelia/Orbit.png)](media/Aurelia/Orbit.png) | [![Accelerating on the lakeside road](media/Aurelia/Hood.png)](media/Aurelia/Hood.png) |

[Scene and Lua](Aurelia/Aurelia.gaze) · [Native driver](Aurelia/Strada.cpp) · [Asset credits](Aurelia/assets/SOURCES.md) · [Caldera city and gameplay video](#gaze-breakwater--caldera)

## Shared renderer

Build this branch alongside a matching Renderer 2 checkout of Gaze-engine. Place it in `../Gaze-engine` or pass `-DGAZE_ENGINE_ROOT=/absolute/path/to/Gaze-engine` when configuring CMake. The engine provides the renderer library, public scene headers and all shaders for both applications. CMake embeds GLSL at build time and rebuilds the library when shader sources change. No separate shader installation is necessary.

## Run Aurelia

Use CMake 3.20+, a C++20 compiler and OpenGL 4.5. The first Aurelia build also needs internet access and Node.js 22+ with npx. The build downloads the pinned Ferrari model, checks the file hash and decodes it locally using glTF Transform. Its redistribution terms could not be verified, so the repository contains the importer in place of the model binary. Subsequent builds reuse the decoded file. No Node or network connection is required during play.

Run these commands from the repository root.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target Aurelia --parallel 4
./build/bin/Aurelia
```

With Visual Studio on Windows, launch `.\build\bin\Release\Aurelia.exe`. Keep the source folder in place. The Aurelia target loads its scene and assets there. The native driver populates the world at startup. Opening the shot file alone in a generic player only provides the camera definitions.

| Input | Action |
|---|---|
| W / S | Accelerate / brake |
| A / D | Steer |
| Space | Handbrake |
| C | Cycle chase, hood and orbit |
| R | Reset car, traffic, damage and debris |
| T | Toggle wet and dry asphalt |
| Esc | Exit |

Default output is 1920 × 1080 on High. Use `--quality medium` or reduce resolution on slower hardware. Ultra and Cinematic enable cascaded shadows and screen-space reflections. The 8192 limit applies to each axis and requires sufficient GPU memory. The 60 FPS target has not been measured on a physical laptop.

```sh
./build/bin/Aurelia --quality ultra --camera 3 --demo
./build/bin/Aurelia --quality high --hybrid-road --layered-paint --demo
./build/bin/Aurelia --size 1600 900 --quality medium --dry
./build/bin/Aurelia --camera 2 --demo --seconds 3.25 --capture hood.png
./build/bin/Aurelia --impact-test --seconds 1.21 --capture contact.png
```

Use `--hybrid-road` for the wet film, local planar mirror and hierarchical screen reflections. The camera and driving inputs remain the same. Press T to compare wet and dry pavement. Medium and higher support screen rays and the road mirror. Low keeps the material response with the environment fallback. `--layered-paint` independently enables the clearcoat shader on compatible hardware.

Driving input takes over from the demo. The native vehicle simulation runs at 120 Hz with at most eight catch-up steps. It uses a bicycle model with combined tire grip and damped pitch, roll and heave. Traffic follows lanes. Impacts deform the body visually and emit sparks and up to 48 dynamic fragments simulated by Gaze's Jolt integration. The vehicle itself uses simplified contact response. The renderer instances roadside meshes, switches median LOD at 38 m, culls distant foliage and uses BC1 for large opaque color maps on compatible hardware.

## راه‌اندازی فارسی

برای اجرای صحنهٔ رانندگی، دستورهای بخش Run Aurelia را از ریشهٔ مخزن اجرا کنید. بار اول مدل فراری خودکار دریافت می‌شود. کلید C دوربین را تغییر می‌دهد، T جاده را خیس یا خشک می‌کند و R خودرو و ترافیک را به نقطهٔ شروع برمی‌گرداند. برای مقایسهٔ بازتاب سطح جاده در حالت خشک و خیس، برنامه را با گزینهٔ `--hybrid-road` اجرا کنید و کلید T را بزنید. برای سایه‌ها و بازتاب‌های دقیق‌تر از گزینهٔ `--quality ultra` استفاده کنید.

---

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

On Linux run `./build/GazeEngine`. With Visual Studio on Windows run `.\build\Release\GazeEngine.exe`. Launch from the repository root so the player can find the scene and scripts.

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

### Renderer integration checks

Caldera and Aurelia link the same renderer target. Keep the two checkouts as siblings or configure the engine location explicitly. On Linux the following commands test the two game cameras without a window. The optional Aurelia build uses its documented model import.

```sh
cmake -S . -B build -DGAZE_ENGINE_ROOT=../Gaze-engine -DBUILD_TESTING=ON -DGAZE_TEST_AURELIA=ON
cmake --build build --target gaze-player Aurelia --parallel 4
ctest --test-dir build --output-on-failure
```

Pass `--layered-paint` to Aurelia to enable independent clearcoat and filtered metallic flakes on the vehicle. Without this option it uses the original paint response. The extra shader path needs 21 fragment texture units and falls back on less capable devices.

For the lake in Aurelia use `--water optical` for reflection and refraction, `--water shore` for Gerstner displacement or `--water ocean` for a wind-driven FFT surface. These settings are optional. Medium and higher use the enhanced water interface on supported hardware. Low keeps the ordinary lake. The wave paths use the shared renderer and add sunlight focusing on submerged receivers. The player reads the same water controls from the project's camera settings.

### Gaze Studio 0.6 source dependency

Use the engine revision recorded in ENGINE_REVISION, or the matching source delivery, and configure with -DGAZE_ENGINE_ROOT pointing to it. Both applications use find_package(Gaze 0.6.0 EXACT) for one copy of Lua, Jolt, physics, the project runtime and embedded renderer. The editor is excluded. No car model is included for the optional Aurelia target. Supply the original local import according to Aurelia/assets/SOURCES.md before building it offline.
