# SIU CHESS ARENA

### An Interactive Campus-Based Chess Tournament Simulation

_Computer Graphics Lab Project — C++ and `graphics.h` (WinBGIm)_

Two students arrive at the Sylhet International University (SIU) campus, register for the
**SIU Chess Championship 2026**, follow a volunteer to the C Lab, play a complete chess
game against each other on the same computer, and the winner receives a trophy in an
animated prize-giving ceremony.

```
Campus Entrance -> Information Office -> Registration -> Volunteer Guidance (corridor)
-> C Lab & Judge -> Chess Match -> Result Screen -> Judge's Announcement -> Prize Ceremony
```

---

## Features

| Area          | What is implemented                                                                                                                                                                                                        |
| ------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Story scenes  | 7 story scenes + main menu, instructions, pause overlay and closing screen                                                                                                                                                 |
| Characters    | Procedurally drawn and animated people (walk cycle, sit, wave, clap, talk, hold/raise trophy), front/back/side views, perspective depth scaling                                                                            |
| Two players   | Player 1: `W A S D` + `E`, Player 2: arrow keys + `Enter`, simultaneous movement with collision detection                                                                                                                  |
| NPCs          | Registration teacher, volunteer with waypoint navigation that waits for slow players, judge, students                                                                                                                      |
| Registration  | Name entry form with validation, error messages, rubber-stamp confirmation animation and ID cards                                                                                                                          |
| Chess         | Full rules engine: all piece moves, check, checkmate, stalemate, castling, en passant, promotion (Q/R/B/N), threefold repetition, fifty-move rule, insufficient material, illegal-move prevention                          |
| Chess UI      | Legal-move highlighting, animated moves, captured pieces, material count, SAN move history, 10-minute clocks, undo/draw/restart by agreement, resign, save/load                                                            |
| Result        | Winner (or draw) detection, animated result screen, judge's announcement, award ceremony with confetti and fireworks                                                                                                       |
| CG algorithms | DDA, Bresenham, midpoint circle & ellipse, scan-line polygon fill, boundary fill, flood fill, Cohen–Sutherland clipping, viewport clipping, 2D homogeneous transforms, perspective projection, particles, double buffering |
| Audio         | Sound effects synthesized in code (no audio files), `M` to mute                                                                                                                                                            |
| Tests         | 23 automated chess-engine tests including perft node counts on 5 standard positions                                                                                                                                        |

---

## Requirements

- **Windows** (WinBGIm is a Win32 library).
- **Dev-C++ 5.11** (TDM-GCC 4.9.2, the usual university lab setup) installed at
  `C:\Program Files (x86)\Dev-Cpp`. Any MinGW g++ that supports `-m32` and C++11 also works;
  edit `DEVCPP_BIN` in `build.bat` if your compiler is somewhere else.
- Nothing else: the WinBGIm (`graphics.h`) source is bundled in `third_party/winbgim` and is
  compiled automatically.

## Build and run

```bat
build.bat            :: builds build\SIU_Chess_Arena.exe
build.bat run        :: builds and starts the game
build.bat tests      :: builds and runs the chess engine unit tests
```

cd /d "E:\Graphics project\CHESS_ARENA"
dir
g++ --version
build.bat
build.bat run

What `build.bat` does:

1. Compiles the nine WinBGIm source files in `third_party\winbgim` with `g++ -m32 -O2` and
   archives them into `build\libwinbgim.a` (only the first time).
2. Collects every `.cpp` file under `src\` and compiles/links them in one command:

```bat
g++ -m32 -std=c++11 -O2 -Wall -DNOMINMAX -Isrc -Ithird_party\winbgim <all src .cpp files> ^
    -o build\SIU_Chess_Arena.exe -static -static-libgcc -static-libstdc++ -Lbuild -lwinbgim ^
    -lgdi32 -lcomdlg32 -luuid -loleaut32 -lole32 -lwinmm -mwindows
```

`-DNOMINMAX` stops `windows.h` (included by `graphics.h`) from defining `min`/`max` macros;
`-lwinmm` is needed for `PlaySound`; `-mwindows` hides the console window.

Git Bash users can use `./build.sh` (incremental, parallel build) and `./shot.sh` (render any
scene to a PNG, see _Testing_).

> **Why a bundled WinBGIm?** The `libbgi.a` shipped with Dev-C++ 5.11 is a 32-bit build of an
> older BGI variant that does not match its own `graphics.h` (no `COLOR()`, no
> `writeimagefile()`), so true-colour graphics would not link. The project therefore compiles
> the original WinBGIm 6.0 source from the University of Colorado with a few documented bug
> fixes (see `third_party/winbgim/PATCHES.md`).

## Controls

| Action                        | Player 1 (White)     | Player 2 (Black)     |
| ----------------------------- | -------------------- | -------------------- |
| Move                          | `W` `A` `S` `D`      | Arrow keys           |
| Interact / talk / sit / enter | `E`                  | `Enter`              |
| Chess moves                   | Mouse (on your turn) | Mouse (on your turn) |

| Global key                      | Effect                                 |
| ------------------------------- | -------------------------------------- |
| `Esc`                           | Pause menu (Resume / Main Menu / Exit) |
| `M`                             | Mute / unmute                          |
| `F1`                            | Show collision boxes (debug)           |
| `F2`                            | Show FPS and current FSM state         |
| `E` / `Enter` / `Space` / click | Advance dialogue                       |

Chess: click one of your pieces, then a highlighted square (dots = quiet moves, red corners
= captures). Right-click deselects. **Undo** and **Restart** need both players to agree; a
**draw offer** must be accepted by the opponent; **Resign** asks for confirmation.

---

## Project structure

```
CHESS_ARENA/
├── build.bat / build.sh / shot.sh     build, run, screenshot helpers
├── src/
│   ├── main.cpp                       entry point
│   ├── core/                          Game loop, FSM, input, audio, shared data
│   │   ├── Game.*                     owns all subsystems, main loop, --shot test mode
│   │   ├── GameStateManager.*         finite-state machine + transition guards + transitions
│   │   ├── GameState.h                state enum
│   │   ├── Scene.h                    scene base class
│   │   ├── InputManager.*             keyboard (held keys + typed chars) and mouse
│   │   ├── AudioManager.*             synthesized WAV sound effects
│   │   └── TournamentData.h           names, IDs, story flags, match result
│   ├── gfx/                           graphics layer
│   │   ├── Renderer.*                 GraphicsRenderer: double buffering, primitives, text, viewports, image cache
│   │   ├── Raster.*                   manual algorithms: DDA, Bresenham, midpoint circle/ellipse, scan-line fill, boundary/flood fill, Cohen–Sutherland
│   │   ├── Transform2D.*              Vec2, Matrix3 (translation, scaling, rotation, composition)
│   │   ├── ParticleSystem.*           confetti, fireworks, sparkles, fountain water
│   │   ├── PieceRenderer.*            vector chess-piece models drawn through a transform matrix
│   │   └── Color.*                    RGB helpers and the shared UI theme
│   ├── ui/Widgets.*                   panels, buttons, text fields, dialogue box, prompts, name tags
│   ├── world/                         game-world objects
│   │   ├── Character.*                procedural animated character
│   │   ├── Player.*                   keyboard-controlled character
│   │   ├── NPC.*                      waypoint-following character + story NPC looks
│   │   ├── CollisionManager.*         circle-vs-AABB collision with sliding response
│   │   ├── DialogueManager.*          typewriter dialogue queue
│   │   └── RegistrationManager.*      name validation and registration
│   ├── chess/                         chess engine (no graphics code)
│   │   ├── ChessTypes.h               pieces, squares, moves, results
│   │   ├── ChessBoard.*               position, FEN, repetition keys
│   │   ├── ChessRulesEngine.*         move generation, legality, check/mate/draw rules, SAN, perft
│   │   └── ChessGameController.*      match controller: history, undo, clocks, results, save/load
│   └── scenes/                        one class per FSM state
│       ├── MainMenuScene, InstructionsScene, PauseScene, GameOverScene
│       ├── CampusScene                Scene 1  - SIU campus entrance
│       ├── OfficeScene                Scene 2  - Information Office
│       ├── RegistrationScene          Scene 2b - registration form
│       ├── CorridorScene              Scene 3  - volunteer guidance
│       ├── ChessRoomScene             Scene 4  - C Lab, judge, seating, result announcement
│       ├── ChessMatchScene            Scene 5  - interactive chessboard
│       ├── ResultScene                Scene 6  - winner / draw screen
│       └── AwardScene                 Scene 7  - prize-giving ceremony
├── tests/chess_tests.cpp              automated chess engine tests
├── third_party/winbgim/               WinBGIm 6.0 source (graphics.h) + patches
└── docs/                              architecture, CG algorithms, tests, viva, demo script
```

## Documentation

| Document                                                         | Contents                                                       |
| ---------------------------------------------------------------- | -------------------------------------------------------------- |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)                     | Feasibility analysis, module design, FSM, game loop, data flow |
| [docs/CG_ALGORITHMS.md](docs/CG_ALGORITHMS.md)                   | Every computer-graphics algorithm and where it is used         |
| [docs/TESTING.md](docs/TESTING.md)                               | Automated tests, manual test cases, performance numbers        |
| [docs/DEMO_SCRIPT.md](docs/DEMO_SCRIPT.md)                       | Step-by-step script for the lab demonstration                  |
| [docs/VIVA_QUESTIONS.md](docs/VIVA_QUESTIONS.md)                 | Viva questions with answers                                    |
| [third_party/winbgim/PATCHES.md](third_party/winbgim/PATCHES.md) | Bugs fixed in the bundled WinBGIm                              |

## Known limitations

- Windows only (WinBGIm uses Win32 GDI).
- The "3D" campus is pseudo-3D (oblique projection, perspective scaling and painter's
  algorithm); `graphics.h` has no depth buffer or 3D pipeline.
- WinBGIm has no alpha blending; translucency is imitated with scan-line dimming.
- `PlaySound` plays one effect at a time (a new effect interrupts the previous one).
- Threefold repetition and the fifty-move rule end the game automatically (no "claim" button).
