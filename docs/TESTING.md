# Testing — SIU Chess Arena

This document records the tests that were run and their actual results. Items that still need
a human playtest are listed separately in section 5.

## 1. Automated chess-engine tests (`tests/chess_tests.cpp`)

Run with `build.bat tests` (or `build_tests.bat`). Result: **23 passed, 0 failed**
(TDM-GCC 4.9.2 `-m32`; also compiled warning-free with g++ 16.2 `-Wall -Wextra -pedantic`).

| # | Test | What it checks |
|---|---|---|
| 1 | Square helpers | `makeSquare`, `fileOf`, `rankOf`, `squareName`, `parseSquare` |
| 2 | Initial setup | 32 pieces on the correct squares, 20 legal moves |
| 3 | FEN round trip / validation | parse → export identity, malformed FEN rejected |
| 4–8 | **Perft** (5 positions) | Node counts equal the published values (table below) |
| 9 | Piece movement | Each piece type from simple positions |
| 10 | Illegal moves | Moving into check, moving a pinned piece, wrong colour, back-rank mate |
| 11 | Checkmate | Fool's mate → SAN `Qh4#`, Black wins, reason Checkmate |
| 12 | Stalemate | Known stalemate position → draw |
| 13 | Castling | Allowed both sides; refused through, out of and into check; after king/rook moved; after rook captured on its home square |
| 14 | En passant | Available only immediately; refused when it exposes the king along the rank |
| 15 | Promotion | `MOVE_NEEDS_PROMOTION`, =Q, =N, capturing promotion `axb1=Q+` |
| 16 | Threefold repetition | Knight shuffles Nf3 Nf6 Ng1 Ng8 ×2 → draw |
| 17 | Fifty-move rule | Half-move clock 99 + quiet move → draw |
| 18 | Insufficient material | KvK, KBvK, KNvK, KB v KB same colour = draw; opposite colours and KNN v K are not; capture leaving KvK |
| 19 | Undo | Restores position, history, result (also after mate) and clocks |
| 20 | Resign / agreement / timeout | Correct winners; timeout vs lone king = draw |
| 21 | SAN | e4, Nf3, O-O, O-O-O, exd5, e8=Q+, Nbd2, N1c2 |
| 22 | Repetition key | En-passant square only counted when a capture is possible |
| 23 | Save / load | Identical FEN, SAN history, clocks and captured pieces |

### Perft results (all match the reference values)

| Position | Depth 1 | Depth 2 | Depth 3 | Depth 4 |
|---|---|---|---|---|
| Start position | 20 | 400 | 8,902 | 197,281 |
| Kiwipete | 48 | 2,039 | 97,862 | – |
| Position 3 | 14 | 191 | 2,812 | 43,238 |
| Position 4 | 6 | 264 | 9,467 | – |
| Position 5 | 44 | 1,486 | 62,379 | – |

Perft exercises every move rule (castling, en passant, all promotions, pins, check evasion),
so these numbers are strong evidence that move generation is correct.

## 2. Scene tests (scripted screenshot harness)

`SIU_Chess_Arena.exe --shot <STATE> <seconds> <out.bmp> [tag]` opens any scene directly with
demo data, jumps to a scripted moment (`tag`), simulates the given game time without input,
and saves the final frame (`shot.sh` converts it to PNG).

**Result: all 46 state/tag combinations ran to completion without crashing and produced a
frame.** The frames were inspected visually during development.

| State | Tags tested |
|---|---|
| MAIN_MENU, INSTRUCTIONS, PAUSED, GAME_OVER | default |
| CAMPUS | default, `door`, `inside` |
| INFORMATION_OFFICE | default, `desk`, `one`, `dialogue`, `registered`, `volunteer`, `leave` |
| REGISTRATION | default, `errors`, `typing`, `success` |
| VOLUNTEER_GUIDE | default, `waiting`, `follow`, `arrived` |
| CHESS_ROOM | default, `briefing`, `seats`, `seated`, `zoom`, `after`, `afterdraw`, `choice`, `drawchoice` |
| CHESS_MATCH | default, `midgame`, `check`, `promotion`, `undo`, `mate` |
| MATCH_RESULT | default (checkmate), `draw`, `resign`, `timeout` |
| AWARD_CEREMONY | default, `handover`, `celebrate`, `draw`, `drawfull` (complete 20 s draw ceremony) |

## 3. Live input tests (real game loop, synthesized OS input)

The game was started normally and driven with Windows `mouse_event` / `keybd_event`
(PowerShell script), and the window was captured.

| Test | Result |
|---|---|
| Main menu → Quick Match by mouse click | Pass |
| Clicking a Black piece on White's turn | Pass — refused with "It is Arif Hossain's turn (White)" |
| Fool's mate played by mouse (f3, e5, g4, Qh4) | Pass — legal moves accepted, CHECKMATE banner, "Nusrat Jahan (Black) wins!", Black's clock had run (09:58) |
| Continue → result screen | Pass — winner's name and "CHECKMATE!" shown |
| Enter on main menu → campus | Pass |
| Holding `W` + `Up` together, then `A` + `Right` together | Pass — both players moved at the same time in their own directions |
| `Esc` in the campus | Pass — pause overlay "Paused during: CAMPUS" |

## 4. Performance and stability

Measured with `--shot <STATE> 4 x.bmp <tag> bench` (update + render time of every frame,
real wall-clock time, 1200×675 window, this development laptop):

| Scene | Average frame time | Possible FPS |
|---|---|---|
| Main menu | 7.3 ms | ~137 |
| Campus | 15.1 ms | ~66 |
| Information Office | 9.1 ms | ~110 |
| Registration | 7.0 ms | ~142 |
| Corridor | 9.8 ms | ~102 |
| C Lab (seating) | 18.0 ms | ~56 |
| C Lab (announcement) | 17.2 ms | ~58 |
| Chess match | 14.1 ms | ~71 |
| Result screen | 13.6 ms | ~73 |
| Award ceremony (celebration) | 17.7 ms | ~57 |
| Closing screen | 4.2 ms | ~238 |

The game loop caps at 60 FPS. The C Lab and ceremony scenes (10+ animated characters plus
particles) run slightly below 60 FPS on this machine; animation is time-based, so they stay
smooth and correctly timed.

**GDI handle stability:** after 3 s and 30 s of the busiest scenes the process held 273–320
GDI objects, bounded by the patched library's caches (no leak). Before the WinBGIm font-leak fix,
every text-size change leaked one font handle.

## 5. Manual playtest checklist (needs two human players)

These involve judgement or long input sequences that were not automated:

- [ ] Full story from Start Tournament to the ceremony without using Quick Match
- [ ] Collision: walls, desks, trees, fountain, benches in every walkable scene (F1 shows boxes)
- [ ] Registration validation messages for empty, digits, symbols, duplicate names
- [ ] Volunteer waits when one player stays behind, resumes when both catch up
- [ ] Each player can only sit on their own chair
- [ ] Castling, en passant and promotion by mouse (rules themselves are unit-tested)
- [ ] Undo / draw offer / restart need the opponent's acceptance; Decline keeps the game
- [ ] Clock running out (set by playing slowly or editing `setClock` for a quick test)
- [ ] Save, play on, Load restores the saved game
- [ ] Draw path: judge never names a winner; Rematch and Joint Ceremony both work
- [ ] Restart Tournament returns to the campus with empty registration
- [ ] Pause → Main Menu → Start again works from every scene
