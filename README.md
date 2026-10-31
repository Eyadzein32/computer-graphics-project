# Computer Graphics Project

Team repo for our Computer Graphics course project (OpenGL / C++).

## Folder layout

| Folder      | What goes in it                                   |
|-------------|---------------------------------------------------|
| `src/`      | `.cpp` source files                               |
| `include/`  | `.h` / `.hpp` headers                             |
| `shaders/`  | GLSL shaders (`.vert`, `.frag`, `.glsl`)          |
| `assets/`   | Textures, models, fonts, sounds                   |
| `libs/`     | GLFW + GLAD (included) and any extra libraries    |
| `docs/`     | Report, screenshots, notes                        |

Build output (`build/`, `.vs/`, `x64/`, `Debug/`, `Release/`, `.exe`) is ignored and never pushed.

## Build and run

**Visual Studio 2022 (Windows):**
1. Install Visual Studio 2022 with the **"Desktop development with C++"** workload (it includes CMake).
2. **File → Open → Folder...** and pick this repo folder.
3. Wait for "CMake generation finished" (GLFW and GLAD are already in `libs/`, no internet or Git needed).
4. Pick **ComputerGraphicsProject.exe** in the green Run dropdown and press **F5**.

If it builds and runs you'll see a window saying **"Setup OK"** with sand lanes you can hover/click. That means GLFW, GLAD, shaders, textures and text all work. Replace the demo in `update()` / `render()` in `src/main.cpp` with the game.

**Command line (any OS):**
```bash
cmake -S . -B build
cmake --build build
./build/ComputerGraphicsProject      # Windows: build\Debug\ComputerGraphicsProject.exe
```

## What's already set up

The drawing code follows the learnopengl.com "Getting Started" chapters (VAO/VBO/EBO, shaders + uniforms, textures, GLM transformations, orthographic projection).

| File | What it gives you |
|------|-------------------|
| `src/main.cpp` | Window (1280x720, OpenGL 4.3 core like the labs), `processInput` / `update(deltaTime)` / `render`, game states and menus |
| `include/renderer.h` | Shape VAOs (rectangle with EBO, circle, triangle, polygon) + one shader. Functions: `drawRect`, `drawGradientRect`, `drawRectOutline`, `drawCircle`, `drawEllipse`, `drawTriangle`, `drawPolygon`, `drawLine`, `drawRoundRect`, `drawTexturedRect`, `drawText`, `drawTextShadow` |
| | Hierarchical models: every shape also takes a parent `glm::mat4` (build it with `glm::translate / glm::rotate / glm::scale`) |
| | Effects as shader uniforms: `setTint(red, amount)` (damage), `setGrayscale(true)` (locked cards), `setCamera(view)` |
| | `loadTexture(path)` (learnopengl + `stb_image.h` from the lab template) for image assets |
| `include/shader.h` | `Shader` class from the learnopengl Shaders chapter (takes code strings instead of file paths) |
| `include/menus.h` | `Button`, `isMouseOver`, `isClicked`, `drawButton`, `drawMenuPanel` for the menus |
| `include/font_data.h` | **Temporary** built-in font until the font asset is added |
| `include/stb_image.h` | Image loader from the lab template (used by `loadTexture`) |
| `libs/` | GLFW, GLAD and GLM, included so it builds offline |

**Coordinates:** 1280 x 720, origin **bottom-left**, y goes **up**. `mousePos` is already converted to these coordinates.

**Submission note:** the course only accepts `.h/.cpp` files, so keep shaders as strings in code and don't rely on image/sound files. The code compiles as one `main.cpp` + headers and uses `#include <glad/glad.h>` like the lab templates, so it also drops straight into the lab Visual Studio template (copy `src/main.cpp` and `include/*.h` next to the template's `main.cpp`).

The full requirements checklist from the project PDF is in [`docs/REQUIREMENTS.md`](docs/REQUIREMENTS.md).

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

## Code style rule

All code follows the **course labs** first, and **learnopengl.com** for anything the labs don't cover
(same function names and structure: `processInput(window)`, `framebufferSizeCallback`, `deltaTime / lastFrame`,
`Shader` class, VAO/VBO/EBO, GLM `model / view / projection`).

## Assets to add later

| Asset | Where it goes | How it is loaded |
|-------|---------------|------------------|
| Ground / background / home base textures (png/jpg) | `assets/textures/` | `loadTexture()` in `renderer.h` (learnopengl Textures chapter) |
| Font (.ttf) | `assets/fonts/` | learnopengl "Text Rendering" (FreeType); replaces the temporary `font_data.h` |
| Sounds (bonus) | `assets/sounds/` | to be decided |

Until then the game uses plain colours (and the temporary font) so everything still runs.
Remember: only `.h/.cpp` files are submitted, so before submitting we must check how the assets reach the graders.
