# Architecture — SIU Chess Arena

## 1. Feasibility analysis: C++ with `graphics.h`

| Requirement | `graphics.h` (WinBGIm) support | Decision |
|---|---|---|
| Windowed true-colour drawing | `initwindow`, `COLOR(r,g,b)`, lines, polygons, ellipses, arcs, text | Used directly through `GraphicsRenderer` |
| Flicker-free animation | Multiple pages: `setactivepage` / `setvisualpage` | Double buffering, pages swap every frame |
| Fast static backgrounds | `getimage` / `putimage` | Each scene renders its scenery once, caches it, then blits it per frame |
| Two players moving at once | `getch`/`kbhit` only deliver one key at a time | Held keys are polled with Win32 `GetAsyncKeyState` (already linked by WinBGIm); typed text still uses `getch` |
| Mouse for chess | `ismouseclick`, `getmouseclick`, `mousex/mousey` | Used for all clicks |
| 3D campus | No 3D pipeline, no depth buffer | **Pseudo-3D**: oblique projection for buildings, perspective trapezoids for floors, depth-scaled characters, painter's algorithm (sort by ground y). The main menu uses a true perspective projection `x' = f·x/z` |
| Transparency | No alpha blending | Imitated with scan-line dimming and colour interpolation |
| Images / sprites | `readimagefile` exists but adds asset files | Everything is procedural (vector art), so there are no asset files |
| Sound | Not part of BGI | `PlaySound` (winmm) with WAV data synthesized in memory |
| Performance | Each `setcolor` creates GDI pens; text creation is slow | Renderer caches colour, line style, font and alignment; patched WinBGIm caches fonts (see PATCHES.md) |

**Conclusion:** the whole project is feasible with `graphics.h` alone. OpenGL was not needed
and was not used.

**Platform limitations:** Windows only; 32-bit build (WinBGIm stores a pointer with
`SetWindowLong`); one sound at a time; pseudo-3D rather than real 3D.

## 2. Compiler and library setup

* Compiler: TDM-GCC 4.9.2 from Dev-C++ 5.11, flags `-m32 -std=c++11 -O2 -DNOMINMAX`.
* Library: WinBGIm 6.0 source in `third_party/winbgim`, built into `build/libwinbgim.a`.
* Link libraries: `-lwinbgim -lgdi32 -lcomdlg32 -luuid -loleaut32 -lole32 -lwinmm`, `-mwindows`.
* The chess engine and its tests use only the standard library (they also build with modern
  g++ 16 without warnings).

## 3. Layered design

```
            +-------------------------------------------------------------+
  scenes/   | MainMenu  Campus  Office  Registration  Corridor  ChessRoom |
            | ChessMatch  Result  Award  Pause  Instructions  GameOver    |
            +------------------------------+------------------------------+
                                           |
            +-------------+  +-------------+-------------+  +-------------+
  world/    | Character   |  | Player / NPC (waypoints)  |  | Dialogue    |
            | Collision   |  | RegistrationManager       |  | Manager     |
            +-------------+  +---------------------------+  +-------------+
            +-------------------------------------------------------------+
  ui/ gfx/  | Widgets | Renderer | Raster | Transform2D | Particles | Pieces |
            +-------------------------------------------------------------+
  core/     | Game (loop) | GameStateManager (FSM) | Input | Audio | Data   |
            +-------------------------------------------------------------+
  chess/    | ChessTypes | ChessBoard | ChessRulesEngine | ChessGameController |
            |                (no graphics: pure standard C++)                   |
            +-------------------------------------------------------------+
  third_party/winbgim  (graphics.h)
```

The chess engine does not depend on any other layer. `ChessMatchScene` is a thin view and
controller on top of `chess::ChessGameController`: it converts mouse clicks into squares and
draws whatever the controller reports.

## 4. Main classes

| Class | Responsibility |
|---|---|
| `Game` | Owns all subsystems; runs the fixed 60 FPS loop; global keys (Esc, F1, F2, M); toasts; `--shot` test mode |
| `GameStateManager` | Finite-state machine: scene registry, transition guards, animated transitions, pause overlay |
| `Scene` | Base class: `onEnter`, `onExit`, `update(dt)`, `render(r)`, `pausable`, `debugSetup` |
| `InputManager` | Held keys and key-press edges (`GetAsyncKeyState`), typed characters (`getch`), mouse clicks |
| `AudioManager` | Builds sound effects as in-memory WAV data and plays them asynchronously |
| `TournamentData` | Shared state: names, IDs, story flags, match result |
| `Renderer` (GraphicsRenderer) | Double buffering, cached GDI state, primitives, text, viewport clipping, `CachedImage` |
| `raster::` | Hand-written scan-conversion, fill and clipping algorithms |
| `Matrix3`, `Vec2` | Homogeneous 2D transforms |
| `ParticleSystem` | Confetti, fireworks, sparkles, fountain water |
| `pieces::` | Polygon chess-piece models rendered through a transform matrix |
| `Character` | Procedural body drawing and animation (walk, sit, poses, facing, perspective scale) |
| `Player` | Keyboard control scheme, movement with collision |
| `NPC` | Waypoint path following, waiting, story NPC appearances |
| `CollisionManager` | Walkable bounds, AABB obstacles, circle–rectangle tests, axis-separated sliding |
| `DialogueManager` | Conversation queue, typewriter reveal, "talking" animation hook |
| `RegistrationManager` | Name validation and normalisation, ID assignment |
| `ChessBoard` | Position state, FEN import/export, repetition keys |
| `ChessRulesEngine` | Pseudo-legal and legal move generation, attack detection, end-of-game tests, SAN, perft |
| `ChessGameController` | Move history, undo stack, captured pieces, clocks, result and reason, save/load |

## 5. Finite-state machine

```
 MAIN_MENU --Start--> CAMPUS --both enter door--> INFORMATION_OFFICE --talk to teacher--> REGISTRATION
     |  \--Quick Match (demo data)--> CHESS_MATCH                                              |
     |  \--Instructions--> INSTRUCTIONS --Back--> MAIN_MENU                       valid names  |
     |                                                                                        v
     |          VOLUNTEER_GUIDE <--volunteer reaches door with players-- INFORMATION_OFFICE (registered)
     |                |
     |                +--arrive at C Lab--> CHESS_ROOM --both seated, judge starts--> CHESS_MATCH
     |                                          ^                                         |
     |                                          |                               game over |
     |                                          +----Continue---- MATCH_RESULT <----------+
     |                                          |
     |                       judge announces -> AWARD_CEREMONY --Restart--> CAMPUS
     |                       (draw: Rematch -> CHESS_MATCH)      --Exit----> GAME_OVER
     |
  any gameplay state --Esc--> PAUSED --Resume--> previous state / Main Menu / Exit
```

**Transition guards** (`GameStateManager::canEnter`): a scene change is refused, with a toast
explaining why, unless its condition holds.

| Target state | Condition |
|---|---|
| `REGISTRATION` | current state is `INFORMATION_OFFICE` |
| `VOLUNTEER_GUIDE` | both players registered |
| `CHESS_ROOM` | registered and the volunteer guidance is complete |
| `CHESS_MATCH` | registered and the judge's briefing is complete |
| `MATCH_RESULT` | the match is finished |
| `AWARD_CEREMONY` | the match is finished and the result has been announced |

## 6. Game loop and timing

`Game::run` measures each frame with `QueryPerformanceCounter`, clamps `dt` to 50 ms, updates
input, the FSM and the active scene, renders into the hidden page, flips pages, and sleeps the
remainder of the 16.7 ms frame. All animation is time-based (`dt` seconds), so speed does not
depend on the frame rate.

## 7. Rendering pipeline of a scene

1. First frame: draw static scenery (using the manual raster algorithms where appropriate)
   and capture it with `getimage` into a `CachedImage`.
2. Every frame: `putimage` the cached background (one fast blit).
3. Draw dynamic objects: animated props, characters and occluding furniture sorted by
   their ground y (painter's algorithm).
4. Draw particles and the UI (objective box, prompts, dialogue box, toasts).
5. `setvisualpage` shows the finished frame.

## 8. Chess engine design

* **Board:** 64-square array (`a1 = 0 … h8 = 63`), side to move, castling rights (4 bits),
  en-passant square, half-move clock, full-move number.
* **Move generation:** pseudo-legal moves for every piece, then each move is applied to a
  copy of the board and rejected if the mover's king is attacked (legal filter). Castling
  checks that the king is not in check, does not pass through an attacked square and does
  not land on one.
* **Game end** (after every move): checkmate → stalemate → insufficient material →
  threefold repetition (position keys include side to move, castling rights and a *capturable*
  en-passant square) → fifty-move rule (half-move clock ≥ 100).
* **Verification:** perft node counts on five standard test positions match published
  values (see TESTING.md), which exercises every move rule including castling, en passant,
  promotion, pins and check evasion.

## 9. Implementation plan (as carried out)

| Phase | Work |
|---|---|
| 1 | Toolchain analysis, WinBGIm build and patches, folder structure |
| 2 | Renderer, input, audio, FSM with guards, main menu |
| 3 | Character renderer and animation, collision, campus scene |
| 4 | Information Office, dialogue system, registration form and validation |
| 5 | Volunteer waypoint navigation, corridor scene |
| 6 | C Lab, judge briefing, seating and sitting animation |
| 7 | Piece models and board rendering |
| 8 | Chess rules engine and perft verification |
| 9 | Two-player chess interaction, clocks, undo/draw/resign/restart, save/load |
| 10 | Result detection and result screen, judge's announcement |
| 11 | Prize-giving ceremony |
| 12 | Particles, sound effects, polish |
| 13 | Screenshot-based scene tests, performance measurement and optimisation |
| 14 | Documentation |
