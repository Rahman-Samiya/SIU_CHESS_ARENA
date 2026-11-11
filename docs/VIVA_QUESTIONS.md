# Viva Preparation — SIU Chess Arena

Answers refer to the actual code so you can open the file during the viva.

## A. Project and tools

**1. Why `graphics.h` and not OpenGL?**
The lab requires BGI-style 2D graphics, and every feature (pseudo-3D campus, animation, chess
UI) can be drawn with 2D primitives plus our own algorithms. OpenGL would hide the
rasterisation that the course is about.

**2. Which `graphics.h` implementation do you use and why is it bundled?**
WinBGIm 6.0 (University of Colorado). Dev-C++'s `libbgi.a` is an older 32-bit variant that does
not match its header (no `COLOR()`, no `writeimagefile`), so we compile the original source
ourselves. We fixed five bugs, e.g. a GDI font-handle leak and an integer division that made all
small text the same size (`third_party/winbgim/PATCHES.md`).

**3. Why is the program 32-bit?**
WinBGIm stores a pointer with `SetWindowLong`, which is only pointer-sized in 32-bit Windows.

**4. How do two players move at the same time when `getch()` returns one key?**
`InputManager::update` polls every key with `GetAsyncKeyState` each frame and stores the
current and previous states. `down(vk)` = held, `pressed(vk)` = down now but not last frame.
`getch()` is still drained every frame for typed characters in the registration form.

## B. Rendering fundamentals

**5. What is double buffering and how is it implemented?**
Two pages exist. `Renderer::beginFrame` calls `setactivepage(back)`, everything is drawn there,
and `endFrame` calls `setvisualpage(back)` and swaps the indices. The user only ever sees
complete frames, so there is no flicker.

**6. How do you keep 60 FPS with a slow library?**
(a) Static scenery is drawn once and cached with `getimage`; each frame it is restored with a
single `putimage`. (b) The renderer only calls `setcolor`/`setlinestyle`/`settextstyle`/
`settextjustify` when the value changes (each call creates GDI objects). (c) The patched
WinBGIm caches fonts. (d) The frame limiter sleeps the rest of each 16.7 ms frame.

**7. What is the painter's algorithm and where is it used?**
Draw from back to front so nearer objects overwrite farther ones. In every walkable scene,
characters and props (trees, benches, desks) are sorted by their ground y coordinate before
drawing (`CampusScene::render`), so a character can walk behind a tree.

**8. How do you fake 3D?**
Buildings use an oblique projection (a depth vector of (+70, −30) gives the side face and roof);
floors are trapezoids converging toward a vanishing point; characters are scaled by
`Character::depthScale(y)` (smaller when higher on screen = farther away). The main menu floor
uses a true perspective projection `x' = cx + f·X/Z, y' = horizon + f·1/Z`.

## C. Scan-conversion algorithms (`src/gfx/Raster.cpp`)

**9. Explain DDA.**
`steps = max(|dx|, |dy|)`; increment x by `dx/steps` and y by `dy/steps` each step and round to
the nearest pixel. Simple but uses floating point and rounding every step.

**10. Explain Bresenham's line algorithm. Why is it better than DDA?**
Integer-only. Keeps an error term `err = dx − dy`; at each step `e2 = 2·err` decides whether to
step in x (`e2 > −dy`), in y (`e2 < dx`) or both. No floating point and no rounding, so it is
faster and exact. Our version handles all octants with step signs `sx`, `sy`.

**11. Explain the midpoint circle algorithm.**
Compute one octant from (0, r): decision `p = 1 − r`; if `p < 0` the midpoint is inside, so keep
y and `p += 2x + 1`; otherwise decrement y and `p += 2(x − y) + 1`. Each computed point is
mirrored to all eight octants (8-way symmetry). `fillCircleMidpoint` draws horizontal spans
between symmetric points instead of single pixels.

**12. How does the midpoint ellipse differ?**
Two regions: in region 1 the slope magnitude is < 1 and we step in x; once
`2·ry²·x ≥ 2·rx²·y` we switch to region 2 and step in y. 4-way symmetry.

**13. Explain the scan-line polygon fill.**
Build an edge table (ymin, ymax, x at ymin, 1/m) ignoring horizontal edges. For each scan line,
collect x intersections of active edges (`ymin ≤ y < ymax`), sort them and fill between pairs
(even–odd rule). Sampling at pixel centres (`y + 0.5`) avoids double-drawing shared vertices.

**14. Boundary fill vs flood fill?**
Boundary fill paints from a seed until it reaches the boundary colour (any interior colour is
replaced). Flood fill replaces only pixels that have the seed's original colour. Both are
4-connected and use an explicit stack instead of recursion to avoid stack overflow. Used for the
SIU crest on the campus building (circle outline + boundary fill).

**15. Explain Cohen–Sutherland clipping.**
Each endpoint gets a 4-bit outcode (left, right, top, bottom). Both codes 0 → accept; bitwise AND
non-zero → reject; otherwise move one outside endpoint to the window edge indicated by its code
using the line equation and repeat.

**16. What is a viewport and how do you use clipping?**
`setviewport(x1,y1,x2,y2,1)` makes BGI clip all drawing to that rectangle. The move-history list
in the chess scene is drawn inside a viewport so the partially scrolled top row is clipped.
`Renderer` keeps the viewport origin so callers still use screen coordinates.

## D. Transformations (`src/gfx/Transform2D.cpp`)

**17. Why homogeneous coordinates?**
With points as [x y 1]ᵀ, translation becomes a matrix multiplication like rotation and scaling,
so any sequence of transforms is one 3×3 matrix.

**18. How do you rotate an object about its own centre?**
`M = T(cx,cy) · R(θ) · T(−cx,−cy)` (`Matrix3::rotationAbout`). Used for sun rays, palm fronds,
ceiling fans, clock hands, confetti, the scene transition diamond, and spinning menu pieces.

**19. Give an example of composite transformation in the project.**
Chess pieces: `M = T(x, baseY) · R(angle) · S(size/110)` maps the piece model (designed in a
100-unit box) to the board, to captured-piece icons, and to the rotating menu decorations
(`PieceRenderer.cpp`).

**20. Where are translation, scaling and rotation each used?**
Translation: character movement, the moving chess piece (interpolated between squares),
clouds, the trophy hand-over. Scaling: button hover, scene-transition diamond, chessboard
zoom-in intro, captured piece shrinking, banners popping in (`easeOutBack`). Rotation: listed
in question 18.

## E. Animation, collision and AI

**21. How is the walking animation produced?**
`walkPhase` grows with time while moving. Leg and arm endpoints are offset by `sin(walkPhase)`
(opposite phase for left/right), and the body bobs by `|sin(walkPhase)|`. The limbs are quads
built from two joint points (`Renderer::limb`).

**22. How does collision detection work?**
Characters are circles at their feet; obstacles are axis-aligned rectangles. Circle–rectangle
test: clamp the centre to the rectangle and compare the distance with the radius. Movement is
resolved one axis at a time so players slide along walls (`CollisionManager::move`).

**23. How does the volunteer navigate?**
A list of waypoints; each frame the NPC moves `speed·dt` toward the current waypoint and
advances when it reaches it. If either player is farther than a threshold, `waiting = true`
stops it and a "Please keep up!" bubble appears.

**24. How are particles simulated?**
Explicit Euler integration: `v += g·dt`, `v *= (1 − drag·dt)`, `p += v·dt`, `life -= dt`.
Confetti pieces are small rectangles rotated by a matrix, with their width modulated by
`|cos|` to look like they flip in 3D.

**25. How are scene transitions animated?**
A square rotated 45° is scaled from the screen centre until it covers the screen
(`GameStateManager::renderTransition`), the scene is swapped, then it scales back down.

## F. Chess engine

**26. How is a legal move generated?**
Generate pseudo-legal moves per piece, apply each to a copy of the board, and reject it if the
moving side's king is then attacked (`ChessRulesEngine::generateLegalMoves`).

**27. How do you detect check, checkmate and stalemate?**
Check: the king's square is attacked by the opponent (`isSquareAttacked`). Checkmate: in check
and no legal move. Stalemate: not in check and no legal move.

**28. Castling conditions?**
King and rook unmoved (castling rights), squares between empty, king not in check, the king
does not pass through or land on an attacked square. Rights are removed when the king or rook
moves or when a rook is captured on its home square.

**29. En passant?**
After a two-square pawn push, the skipped square becomes the en-passant target for exactly one
move. The captured pawn is removed from the square behind the target. The move is still
checked for legality (e.g. horizontal pins).

**30. Draw rules?**
Threefold repetition (same position key three times: placement, side to move, castling rights
and a capturable en-passant square), fifty-move rule (half-move clock reaches 100), and
insufficient material (K v K, K+B v K, K+N v K, only same-coloured bishops), plus stalemate and
agreement.

**31. What is perft and why does it prove correctness?**
Perft counts all leaf nodes of the legal move tree to a fixed depth. Published counts exist
for standard positions; matching them (e.g. 197,281 at depth 4 from the start, 97,862 at depth 3
for "Kiwipete") means move generation is exactly right, including castling, en passant,
promotions, pins and check evasions.

**32. Why is the chess engine separated from the graphics?**
So it can be unit-tested without a window, reused, and so a visually correct board can never
hide an incorrect rule. The scene only calls the controller's API.

**33. How does undo work?**
The controller pushes the full board state, result and clocks onto an undo stack before each
move; `undo()` pops it. The UI only allows it after the opponent agrees.

**34. How do you prevent a player from moving the opponent's pieces?**
`ChessMatchScene::onSquareClicked` only selects pieces of `sideToMove()`, and
`ChessGameController::tryMove` independently rejects wrong-colour moves.
