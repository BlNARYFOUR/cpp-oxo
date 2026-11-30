# cpp-async-oxo

A small tic-tac-toe (OXO) game in C++17 that demonstrates
[cpp-tiny-di-container](https://github.com/blnaryfour/cpp-tiny-di-container):
dependency injection, a composition root, module registration and `AsyncResult`.

You play X against the computer. The computer "thinks" on a worker thread and its move is delivered
back on the main thread through `AsyncResult`.

## Build

Requires CMake 3.20+ and a C++17 compiler. The game window uses [raylib](https://www.raylib.com/),
fetched automatically with `FetchContent`.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

Run the game:

```powershell
.\build\oxo.exe
```

On Linux or macOS, run `./build/oxo`.

To build and test only the game logic (no raylib, no window):

```sh
cmake -S . -B build -DOXO_BUILD_GAME=OFF
cmake --build build
ctest --test-dir build --output-on-failure
```

Controls: click a cell to play, `R` restarts, `D` switches difficulty (Easy = random, Hard = minimax).

## How the library is used

| Concept | Where |
|---|---|
| Module registration | [`src/Modules/GameModule.cpp`](src/Modules/GameModule.cpp) |
| Singleton and multi-binding (`IMoveStrategy`: Easy, Hard) | same file |
| Composition root (`appInjector()`) | [`src/App/main.cpp`](src/App/main.cpp) |
| `AsyncResult` + `.then` / `.onError` on the main thread | [`src/Game/GameSession.cpp`](src/Game/GameSession.cpp) |
| Pumping the main-thread queue | [`src/App/OxoWindow.cpp`](src/App/OxoWindow.cpp) |

Worker threads only receive copies (a board snapshot and the strategy), never the container or the session.
Restarting while the computer is thinking discards the stale result.

## Vendored library

A copy of the DI library lives in [`third_party/cpp-tiny-di-container`](third_party/cpp-tiny-di-container),
so upstream changes cannot affect this build. See its `VENDORED.md` for the version and how to update it.

## License

MIT
