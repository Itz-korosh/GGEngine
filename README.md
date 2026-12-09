# GGEngine

A lightweight, open-source C++ game engine designed to make getting started with game development straightforward.

> **Version: 0.0.33 — pre-alpha.** This is an early release. The engine is usable for small 2D projects, but APIs may change and some planned systems are not implemented yet. This release has been tested on Windows.

## What a game looks like

```cpp
#include <GGEngine/GGEngine.hpp>

int main() {
    UI::Window win("My First Game", 800, 600);
    UI::DrawComponent draw(win);
    Input::Keyboard kb;

    win.setBackground(UI::RGB(30, 30, 40));

    Vector::Vec2D pos(100.0f, 100.0f);
    const float speed = 200.0f;   // pixels per second

    win.run([&](float dt) {
        if (kb.isKeyDown(Input::Keyboard::Left))  pos.x -= speed * dt;
        if (kb.isKeyDown(Input::Keyboard::Right)) pos.x += speed * dt;
        if (kb.isKeyDown(Input::Keyboard::Up))    pos.y -= speed * dt;
        if (kb.isKeyDown(Input::Keyboard::Down))  pos.y += speed * dt;

        draw.DrawRect(pos, 50, 50, UI::RGB(255, 128, 0));
    });
}
```

That is a complete game: a window with an orange square you can move with the arrow keys.

## Features

- **Window:** title, size, position, fullscreen, VSync, with a one-call game loop (`win.run(...)`)
- **2D drawing:** pixels, rectangles and triangles, in RGB or RGBA (with transparency)
- **Keyboard and mouse:** held, just-pressed and just-released checks, mouse position, movement and scroll wheel
- **Time:** delta time, FPS, elapsed time, time scale, and `Timer` objects
- **Math:** `Vec2D` and `Vec3D` with operators (`a + b`, `v * 2.0f`, `length()`, `normalized()`, `dot()`, ...) and a `Random` class
- **Collision:** box-vs-box overlap checks in 2D and 3D
- **Asset loading:** image loading through the AssetLoader module, with decoded image data available as `BufferedImage`
- **File I/O:** basic file access through the engine's FIO module
- **Few dependencies:** SDL3 (windowing and input) and GLAD (OpenGL loader), with OpenGL 2.1 from your graphics driver

## Known limitations

GGEngine is pre-alpha. Before you build something big on it, know that:

- **Windows only for now**, built with MinGW (`g++`). It was developed on Windows 7. Linux and macOS are not supported yet.
- **No built-in audio system yet.** Audio is not part of version 0.0.33.
- **No built-in text-rendering system yet.**
- **2D drawing only.** `Vec3D` and `Object3D` exist, but there is no 3D rendering yet.
- **Drawing uses simple OpenGL 2.1 immediate mode.** It is fine for hundreds of shapes, not for tens of thousands.
- **The API will change.** For example, the `DrawComponent` functions (`DrawRect`, ...) will be renamed to match the rest of the engine (`drawRect`, ...), and a simpler `App` wrapper is planned.
- **One window per program.** Keyboard and mouse state is global.

## Getting started

1. Get the **GGEngine SDK** (a folder with headers and a static library, like SDL's). Download it from the project's Releases page, or [build it yourself](docs/getting-started.md#building-the-sdk-from-source).
2. Follow **[Getting started](docs/getting-started.md)** to set up your first game. It takes about five minutes.
3. Look things up in the **[API reference](docs/api-reference.md)**.

### Requirements

- Windows
- MinGW-w64 `g++` (C++17) and GNU make (`mingw32-make`)
- A graphics driver with **OpenGL 2.1** support (a normal GPU driver; a virtual machine without 3D acceleration will not work)

## Documentation

| Document | What it covers |
|---|---|
| [Getting started](docs/getting-started.md) | Setup, your first game, core concepts, troubleshooting |
| [API reference](docs/api-reference.md) | Every class and function |

## Project layout

```
GGEngine/
├── src/            engine source code and modules
├── include/        dependency headers (including SDL3 and GLAD)
├── lib/            dependency libraries
├── dll/SDL3/       SDL3 runtime DLL
├── bin/            build output and release files
├── IDE/            reserved for the future editor
└── Makefile        builds the engine and its library/SDK
```

## Included demo

The 0.0.33 release includes a Cookie Clicker demo built with GGEngine. The demo uses `cookie.png` beside the executable when that image is supplied, and stores its progress in `cookieclicker.txt`.

## Version 0.0.33

This release represents the current working engine snapshot. Audio is **not implemented** in this version. Do not expect an audio API or audio playback support.

## Contributing

Bug reports, ideas and pull requests are welcome. Because the engine is pre-alpha, please open an issue to talk about a larger change before writing it.

## License

See [LICENSE](LICENSE). GGEngine uses [SDL3](https://libsdl.org) and [GLAD](https://github.com/Dav1dde/glad), which have their own licenses.
