# Flappy Seagull

Guide a seagull through gaps between pipes. Each pair you clear earns one point.
As your score rises, the pipes move faster and the gaps narrow.

Press **Space**, **Up**, or the **left mouse button** to flap. Use **P** to pause
or resume, **R** to restart, and **Esc** to quit.

## Build

All platforms require a C++17 compiler, CMake 3.28 or newer, and Git.
CMake fetches SFML 3.1.0 on the first graphical build.

### Linux and macOS

On macOS, use the Xcode Command Line Tools. On Linux, install the SFML
development dependencies. For Debian and Ubuntu, run the following command.

```sh
sudo apt install build-essential libx11-dev libxrandr-dev libxcursor-dev libxi-dev \
    libudev-dev libgl1-mesa-dev libfreetype-dev libharfbuzz-dev libflac-dev libvorbis-dev
```

Build and run from the project root on either platform.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/bin/flappy_seagull
```

### Windows

Use Visual Studio 2022 with the Desktop development with C++ workload.
Run these commands in PowerShell from the project root.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
.\build\bin\Release\flappy_seagull.exe
```

## Tests

Run `ctest --test-dir build -C Release --output-on-failure` after building.
For simulation tests without SFML or assets, configure with
`-DFLAPPY_BUILD_GAME=OFF`.
