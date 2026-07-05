# Halo Zoom Sensitivity Calculator (GUI)

A standalone desktop application for calculating Halo: MCC zoom sensitivity manipulations. Built with Dear ImGui, it searches for zoom sensitivity values and mouse movement combinations that produce precise in-game camera angle alignments.

## Features

- Intuitive graphical interface built with Dear ImGui
- Calculates valid zoom sensitivity manipulations
- Displays results in a sortable, scrollable table
- Copy results to the clipboard as plain text
- Configurable starting angle, target angles, zoom factor, turn counts, and search depth
- Self-contained calculation library (`zoomsens_calc.h`) that can be reused in other projects

## Build (Manjaro)

Install dependencies:

```bash
sudo pacman -S --needed base-devel cmake glfw-x11 mesa
```

(If you're using Wayland, `glfw-wayland` also works.)

Build the project:

```bash
mkdir build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

Run:

```bash
./zoomsens_gui
```

## Usage

1. Enter the desired input values.
2. Click **Calculate**.
3. View the matching zoom sensitivity values and mouse movement combinations in the results table.
4. Use **Copy Results as Text** to copy the output to the clipboard.

To prevent excessively long searches, **Max Dots** is limited to 60.

## Project Structure

- `main.cpp` — GUI implementation (GLFW + OpenGL3 backend with Dear ImGui)
- `zoomsens_calc.h` — Core calculation library
- `imgui/` — Dear ImGui source files required for the application
- `CMakeLists.txt` — CMake build configuration
