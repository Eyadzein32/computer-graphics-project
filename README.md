# Tower Defense

A 2D lane-defense game written in C++ and modern OpenGL, with no game engine. Place defenders, dodge what the mobs throw at you, and hold the village through three waves.

![Defending four lanes in wave 2](docs/gameplay.jpg)

**[Download for Windows or Mac](https://github.com/Eyadzein32/computer-graphics-project/releases/latest)**

| Main menu | Opening story |
| --- | --- |
| ![Main menu with Start, Sound and Exit](docs/menu.jpg) | ![Steve facing the raiders outside his house](docs/story.jpg) |

## How to play

1. Click one or more lanes, then a card at the top, to place a defender.
2. Defeated enemies drop emeralds. Walk a defender into them to collect, then spend them on more defenders.
3. Clear all three waves to win. If one enemy reaches your base, you lose.

| Control | Action |
| --- | --- |
| Left click | Select or deselect a lane, pick a card |
| <kbd>W</kbd> / <kbd>↑</kbd> | Defenders in the selected lanes jump, to dodge low shots |
| <kbd>S</kbd> / <kbd>↓</kbd> | Defenders in the selected lanes duck, to dodge high shots |
| <kbd>Esc</kbd> | Pause |
| <kbd>Space</kbd> | Skip the story |

### Defenders

You start with 30 emeralds, enough for three melee fighters.

| Defender | Cost | Health | What it does |
| --- | --- | --- | --- |
| Melee | 10 | 5 | Walks forward and swings a sword |
| Ranged | 20 | 5 | Walks forward and throws potions |
| Golem | 30 | 7 | Stands still and blocks the lane |

### Enemies

| Enemy | Appears from | Health | Damage | How to beat it |
| --- | --- | --- | --- | --- |
| Skeleton | Wave 1 | 5 | 1 | Shoots high, so duck |
| Spider | Wave 2 | 5 | 1 | Shoots low, so jump |
| Ravager | Wave 3 | 7 | 2 | Charges in close, and moves faster than the others |

## How it's built

Everything on screen goes through a small renderer we wrote on OpenGL 4.3, following the structure taught on [learnopengl.com](https://learnopengl.com).

| File | Role |
| --- | --- |
| [`src/main.cpp`](src/main.cpp) | Window, input, game loop, waves, collisions and menus |
| [`include/renderer.h`](include/renderer.h) | Shapes, gradients, textures and text, drawn with one shader |
| [`include/players.h`](include/players.h), [`include/enemies.h`](include/enemies.h) | Characters: movement, attacks, health |
| [`include/cards.h`](include/cards.h) | Defender cards that lock and unlock with your emeralds |
| [`include/cutscene.h`](include/cutscene.h) | The animated opening, with speech bubbles and voice lines |
| [`include/sound.h`](include/sound.h) | Music and sound effects |
| [`packaging/`](packaging) | Builds the Windows installer and the Mac app |

- **Parented models:** any shape can hang off a parent transform, so a character and its weapon move together.
- **Shader effects:** characters turn redder as they lose health, and cards you can't afford go grey.

**Libraries:** GLFW, GLAD, GLM, stb_image, irrKlang (miniaudio in the downloads)

## Build it yourself

You need Windows and Visual Studio 2022 with the **Desktop development with C++** workload. The libraries are in [`libs/`](libs), so nothing else has to be installed.

1. In Visual Studio, choose **File → Open → Folder** and pick this repository.
2. Wait for CMake to finish.
3. Choose **ComputerGraphicsProject.exe** in the Run menu and press <kbd>F5</kbd>.

The Windows and Mac downloads are built by the [release workflow](.github/workflows/release.yml).

## Credits

A team project for Computer Graphics (DMET 502) at the German University in Cairo, Winter 2026. See the [contributors](https://github.com/Eyadzein32/computer-graphics-project/graphs/contributors).

Sound sources and licences are listed in [`assets/sounds/CREDITS.txt`](assets/sounds/CREDITS.txt). Minecraft and its characters belong to Mojang Studios; the theme is used here only for a non-commercial student project.
