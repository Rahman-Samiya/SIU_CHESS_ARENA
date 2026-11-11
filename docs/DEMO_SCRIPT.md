# Lab Demonstration Script (about 12 minutes)

Two presenters: **Presenter A** plays Player 1 (keyboard left side: `W A S D` + `E`),
**Presenter B** plays Player 2 (arrow keys + `Enter`). Both use the mouse during the chess game.

## 0. Before the demo (1 min)
1. Run `build.bat` once so the executable exists; start with `build.bat run`.
2. Delete `saves\siu_match.sav` if you want the Load button to show "no saved match" first.
3. Turn the volume up (sound effects are part of the demo; `M` mutes).

## 1. Main menu (1 min)
* Point out: the perspective chessboard floor (true perspective projection, filled with the
  hand-written scan-line algorithm), the moon (midpoint circle), the floating pieces
  (rotation + scaling matrices), the pulsing title and button hover scaling.
* Open **Instructions** briefly, then **Back to Menu**, then **Start Tournament**.
* Note the rotating-diamond scene transition (scaling + rotation).

## 2. Scene 1 — Campus (1.5 min)
* Both players walk at the same time (simultaneous keyboard input).
* Walk behind a tree to show the painter's algorithm; bump into the fountain and a bench to
  show collision with sliding. Press **F1** to show the collision boxes, then F1 again.
* Point out the moving clouds and birds, the waving flag (sine-deformed polygon), sun rays
  (rotation), fountain water (particles), walking students (waypoint NPCs).
* Walk Player 1 to the Information Office door: the `[E] Enter Information Office` prompt
  appears; press `E`. Show the objective change ("the other player must also enter").
  Player 2 enters with `Enter`.

## 3. Scene 2 — Information Office and registration (2 min)
* Both walk to the desk. Show that the prompt asks for **both** participants.
* Talk to Ms. Tahmina; advance the dialogue (typewriter effect).
* In the form, demonstrate validation: leave a field empty and press Register, type a digit
  ("Arif2"), type the same name in both fields. Then enter two valid names.
* Show the confirmation animation (stamp: scaling + rotation; ID cards: translation; confetti).
* Back in the office: the teacher confirms the registration with names and IDs, the
  volunteer Rafi walks in and introduces himself.

## 4. Scene 3 — Volunteer guidance (1 min)
* Follow Rafi. Let Player 2 stay behind: Rafi stops and says "Please keep up!" (waiting
  behaviour of the waypoint navigation). Catch up and reach the C Lab door.

## 5. Scene 4 — C Lab and judge (1 min)
* Rafi introduces the players to the judge Mr. Kamal; the judge explains the rules.
* Each player walks to their own glowing chair and presses their interact key: sitting
  animation. Point out the rotating ceiling fans.
* The judge starts the match; zoom-in transition to the board.

## 6. Scene 5 — Chess match (3 min)
Suggested sequence (shows special rules quickly):
1. `e4 e5`, `Nf3 Nc6`, `Bc4 Bc5` — show legal-move dots, capture markers, the move animation
   (translation along an arc), SAN history, the clocks.
2. Player 2 clicks a white piece → "It is …'s turn" (wrong-player prevention).
3. White castles `O-O` (king two squares) — the rook animates too.
4. Press **Undo** → the opponent must accept; press **Decline** once, then **Accept**.
5. Press **Save**, make a move, press **Load** → the saved position returns.
6. To finish quickly use **Restart** (both agree) and play Fool's Mate:
   `f3 e5`, `g4 Qh4#` → "CHECKMATE!" banner, confetti.
   *(Alternative: Offer Draw → Accept to demonstrate the draw path.)*

## 7. Scenes 6–7 — Result and ceremony (1.5 min)
* Result screen: winner's registered name, reason (checkmate), number of moves, rotating
  light rays, fireworks.
* Back in the C Lab the judge announces the champion (or explains the draw, never naming a
  winner for a draw).
* Prize-giving ceremony: the teacher brings the trophy, the winner walks to the award
  position, trophy hand-over (translation), trophy raised, confetti, congratulations banner,
  judge/volunteer/runner-up clapping.
* Click **Restart Tournament** to show the loop back to the campus, or **Exit** for the
  closing screen.

## 8. Code walk-through (if asked, 2 min)
* `src/gfx/Raster.cpp` — DDA, Bresenham, midpoint circle/ellipse, scan-line fill, boundary fill,
  Cohen–Sutherland.
* `src/gfx/Transform2D.cpp` — homogeneous matrices; `rotationAbout`.
* `src/core/GameStateManager.cpp` — FSM guards and transition animation.
* `src/chess/ChessRulesEngine.cpp` — legal move filter; run `build.bat tests` to show 23/23
  tests passing including perft.
* Press **F2** to show the FPS counter and the current FSM state.

## Backup plan
If something goes wrong mid-demo, `Esc → Main Menu → Quick Match (Demo)` jumps straight to the
chess match with demo names, and the rest of the story (result, judge, ceremony) still follows.
