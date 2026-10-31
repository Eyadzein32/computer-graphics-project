# Computer Graphics Project

Team repo for our Computer Graphics course project (OpenGL / C++).

## Folder layout

| Folder      | What goes in it                                   |
|-------------|---------------------------------------------------|
| `src/`      | `.cpp` source files                               |
| `include/`  | `.h` / `.hpp` headers                             |
| `shaders/`  | GLSL shaders (`.vert`, `.frag`, `.glsl`)          |
| `assets/`   | Textures, models, fonts, sounds                   |
| `libs/`     | Extra libraries you add later (e.g. stb_image)    |
| `docs/`     | Report, screenshots, notes                        |

Build output (`build/`, `.vs/`, `x64/`, `Debug/`, `Release/`, `.exe`) is ignored and never pushed.

## Build and run

**Visual Studio 2022 (Windows):**
1. Install Visual Studio 2022 with the **"Desktop development with C++"** workload (it includes CMake).
2. **File → Open → Folder...** and pick this repo folder.
3. Wait for "CMake generation finished" (the first time it downloads GLFW, GLAD and GLM, needs internet).
4. Pick **ComputerGraphicsProject.exe** in the green Run dropdown and press **F5**.

If it builds and runs without errors, your setup is working. `src/main.cpp` is an empty placeholder: replace it with your own code.

**Command line (any OS):**
```bash
cmake -S . -B build
cmake --build build
./build/ComputerGraphicsProject      # Windows: build\Debug\ComputerGraphicsProject.exe
```

## Where to add code

- New `.cpp` files in `src/` are picked up automatically (re-run CMake / save CMakeLists.txt in VS).
- Put shaders in `shaders/`. The `SHADER_DIR` path points to this folder, e.g. `std::string(SHADER_DIR) + "player.vert"`.
- Load assets using the `ASSET_DIR` path, e.g. `std::string(ASSET_DIR) + "textures/wood.png"`.

## First-time setup (each teammate)

1. Accept the GitHub invite email.
2. Install [Git](https://git-scm.com/downloads) and [Git LFS](https://git-lfs.com), then run once:
   ```bash
   git lfs install
   ```
3. Clone the repo:
   ```bash
   git clone https://github.com/Eyadzein/computer-graphics-project.git
   ```

Prefer clicking to typing? [GitHub Desktop](https://desktop.github.com) does all of this with buttons and handles LFS automatically.

## Daily workflow

```bash
git pull                      # 1. ALWAYS get the latest before you start
# ...work...
git add .
git commit -m "Add lighting shader"   # 2. short message saying what you changed
git push                      # 3. share it with the team
```

## Team rules

- **Pull before you start, push when you finish.** Avoids most conflicts.
- **Tell the group chat before editing a file someone else is working on.**
- **Big assets** (textures, models, `.blend`, video) are stored with Git LFS automatically, so just add them to `assets/` as normal.
- **Bigger features:** work on a branch (`git checkout -b feature/camera`) and open a Pull Request so someone can review before merging into `main`.
- Don't commit build folders or `.exe` files (the `.gitignore` already blocks them).
