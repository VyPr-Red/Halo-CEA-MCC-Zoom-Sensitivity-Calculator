# Halo Zoom Sensitivity Calculator (GUI)

A standalone desktop app for the zoom-sensitivity manipulation calculator, built with
Dear ImGui. It's a straight port of `ZoomSensCalc.cpp` — same math, same
`viewAngleIncrementFinder` / `dotTowardAngle` / `angleAfterTurns` / `calcZoomSensManip`
logic, verified to produce **bit-for-bit identical** output to the original CLI tool for
matching inputs (including an original quirk in the CLI where the un-namespaced `abs()`
call resolves to integer `abs(int)` rather than a float overload — that behavior is
intentionally preserved in `zoomsens_calc.h` and documented with a comment there).

## Build on Manjaro

Install dependencies:

```bash
sudo pacman -S --needed base-devel cmake glfw-x11 mesa
```

(If you're on Wayland, `glfw-wayland` also works; either provides the `glfw3` pkg-config
file CMake needs.)

Build:

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

Run:

```bash
./zoomsens_gui
```

## Usage

- Fill in the inputs on the left (defaults match the original `main()`'s example values).
- Click **Calculate**.
- Results appear in a scrollable, sortable-by-eye table on the right: Zoom Sensitivity
  Value, Dots to 1st Angle, and 2nd Angle Extra Dots — same three fields the CLI printed.
- **Copy results as text** puts a plain-text version (matching the CLI's original
  formatting) on your clipboard.
- Max Dots is capped at 60 in the GUI as a safety guard, since the search is O(maxDots^3)
  and the original only ever used 15.

## Files

- `main.cpp` — the GUI (GLFW + OpenGL3 backend, ImGui widgets)
- `zoomsens_calc.h` — the ported calculation logic (no GUI dependencies; you could drop
  this into another project or write a quick CLI wrapper around it)
- `imgui/` — trimmed Dear ImGui source (only what's needed to build)
- `CMakeLists.txt` — build config
