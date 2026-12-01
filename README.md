# FunBun

**FunBun** is an open-source Counter-Strike 2 client modification for Windows and Linux. It combines a Panorama-based interface with visual, HUD, and gameplay features, with active development focused on ESP, player movement experiments, and runtime stability.

## Features

### Visuals
- **ESP** — player information panels and an experimental skeleton-style overlay.
- **Glow** — player, weapon, bomb, and other supported entity highlighting.
- **Player information** — in-world player details.
- Additional visual options inherited from the current feature set, including viewmodel and scope-related customization.

> ESP is still being developed. The current skeleton markers are provisional points, not a finished bone-based skeleton, and the box, distance, and health options are not yet fully implemented.

### HUD and sound
- Bomb plant and defuse alerts.
- Bomb status and timer panels.
- Killfeed preservation.
- Sound visualizations for supported game events.

### Movement development
- **Fly** — the settings and movement calculation code exist, but the feature is intentionally disabled in the live game loop. The current-build `CCSGOInput::CreateMove` hook is a fail-closed probe that forwards the engine call unchanged; it does not yet apply movement input or enable flight.
- **Wall / Noclip** — planned as a separate collision/movement feature. It is not implemented yet. It must not be confused with ESP or camera-only Freecam.

These features are documented as work in progress, not as working gameplay functionality.

## Releases

Download the latest **FunBun** release from the [GitHub Releases](https://github.com/zmlsaggg/FunBun/releases) page. Windows releases provide `FunBun.dll`.

Release tags use the format `v0.47`, `v0.48`, and so on; the displayed release names use **FunBun vX.YY**.

## Building from source

### Windows

Requirements:
- Visual Studio 2022 or newer
- Desktop development with C++ workload
- Windows SDK

Open the Visual Studio solution in the repository root and build **Release | x64**. The output binary is:

```
x64/Release/FunBun.dll
```

### Linux

Requirements:
- CMake 3.24+
- GCC 14+ or Clang 18+

Configure and build:

```bash
cmake -DCMAKE_BUILD_TYPE=Release -B build
cmake --build build -j"$(nproc)"
```

The shared library is produced in:

```
build/Source/libFunBun.so
```

## Development notes

- The project targets the current Counter-Strike 2 build; signatures and runtime interfaces can change after game updates.
- Runtime hooks are installed only when their required patterns and live objects pass validation.
- Fly remains detached until a movement integration point is validated. A successful compile or hook installation alone does not establish that flight works or is safe.
- ESP, Fly, and Wall/Noclip have separate implementation paths and should be tested independently.

## Credits and license

FunBun is developed as an independent project using an upstream open-source codebase as its foundation. Upstream license and copyright notices are retained in [LICENSE](LICENSE).

This project is distributed under the MIT License.
