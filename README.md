# Snake Game

A classic Snake game written in C++ with [raylib](https://www.raylib.com/). It runs natively on desktop and in the browser via WebAssembly (Emscripten).

**Play it online:** https://abdul-rafay-mirza.github.io/snake_game/

## Controls

| Input | Action |
|-------|--------|
| `W` / `A` / `S` / `D` | Move up / left / down / right |
| Swipe (touch devices) | Change direction |
| Mouse / tap | Click menu buttons |

Eat the red food to grow and score. The game ends if you hit a wall or your own body.

## Project structure

```
snake_game/
├── game.cpp        # All game code
├── Makefile        # Desktop and web build targets
├── web/
│   ├── shell.html          # HTML page for the web build
│   ├── libraylib.web.a     # raylib prebuilt for WebAssembly
│   └── raylib.h            # raylib header matching that library
└── .github/workflows/pages.yml   # Builds and deploys to GitHub Pages
```

## Building for desktop (Windows / Linux)

**Requirements:** a C++17 compiler, `make`, and raylib installed on your system.

```bash
cd snake_game
make          # build to out/game
make run      # build and run
make clean    # remove build outputs
```

## Building for the web

**Requirements:** [Emscripten](https://emscripten.org/) (`em++` on your PATH), `make`, and Python 3 for the local server.

The repo already includes raylib prebuilt for WebAssembly (`web/libraylib.web.a` and `web/raylib.h`), so there's nothing else to set up:

```bash
make web      # builds web/index.html, index.js and index.wasm
make serve    # builds, then serves at http://localhost:8080
```

Browsers won't load `.wasm` files from `file://`, so always use a local server.