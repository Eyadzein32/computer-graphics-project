# Computer Graphics Project

Team repo for our Computer Graphics course project (OpenGL / C++).

## Folder layout

| Folder      | What goes in it                                   |
|-------------|---------------------------------------------------|
| `src/`      | `.cpp` source files                               |
| `include/`  | `.h` / `.hpp` headers                             |
| `shaders/`  | GLSL shaders (`.vert`, `.frag`, `.glsl`)          |
| `assets/`   | Textures, models, fonts, sounds                   |
| `libs/`     | Third-party libraries (GLFW, GLAD, GLM, stb...)   |
| `docs/`     | Report, screenshots, notes                        |

Build output (`build/`, `.vs/`, `x64/`, `Debug/`, `Release/`, `.exe`) is ignored and never pushed.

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
