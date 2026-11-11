# Computer Graphics Concepts and Where They Are Used

Every hand-written algorithm lives in `src/gfx/Raster.cpp` (scan conversion, fills, clipping)
and `src/gfx/Transform2D.cpp` (matrices). They use only `putpixel`, `getpixel` and `bar`
(for 1-pixel-high spans) from `graphics.h`; the geometry is computed by our code.
Each use in a scene is marked in the source with a `// CG ALGORITHM:` or `// CG TRANSFORM:`
comment, so `grep -rn "CG ALGORITHM\|CG TRANSFORM" src` lists all of them.

Most of these algorithms run while a scene builds its **cached static background**. Pixel-by-
pixel algorithms are slow through GDI, so running them once per scene and caching the result
keeps the game at its frame rate.

## 1. Line drawing

| Algorithm | Function | Used in |
|---|---|---|
| DDA | `raster::lineDDA` | Main campus lawn grass strokes; chess-match backdrop diagonal pattern; office bookshelf board edges and window mullions; corridor ceiling grid; chess-room tile rows; award backdrop pleats and plank seams |
| Bresenham | `raster::lineBresenham` | Campus walkway paving joints; office floor grout (after clipping); corridor wall-tile joints; chess-room radiating floor lines; result-screen header rules; award stage planks and beam edges |
| Thick Bresenham (square brush) | `raster::thickLineBresenham` | Campus walkway kerbs |

## 2. Circles and ellipses

| Algorithm | Function | Used in |
|---|---|---|
| Midpoint circle (outline, 8-way symmetry) | `raster::circleMidpoint` | Main-menu moon halo; campus sun ring and SIU crest ring; office clock rims; SIU emblems in office, corridor, chess room and auditorium |
| Midpoint circle filled with spans | `raster::fillCircleMidpoint` | Main-menu moon; campus sun; office clock face; chess-room window tree crowns; result-screen glow rings |
| Midpoint ellipse (regions 1 and 2) | `raster::ellipseMidpoint` | Chess-room wall clock (seen obliquely); corridor water jug; auditorium balloons |

## 3. Polygon filling

| Algorithm | Function | Used in |
|---|---|---|
| Scan-line fill (edge table, active edges, even–odd) | `raster::fillPolygonScanline` | Main-menu perspective chessboard floor; campus main walkway; office and corridor perspective floor tiles (`sceneart::perspectiveFloor`); corridor water jug; chess-room floor; result-screen floor tiles; auditorium curtains, stage floor and spotlight beams |
| Boundary fill (4-connected, explicit stack) | `raster::boundaryFill4` | SIU crest on the campus building; SIU emblem on the office desk; SIU roundel on the corridor banner; chess-room banner emblems; auditorium emblems |
| Flood fill (4-connected, explicit stack) | `raster::floodFill4` | Campus Information Office "i" badge |

Library primitives (`fillpoly`, `fillellipse`, `bar`) are used for the many dynamic shapes
that are redrawn every frame (characters, chess pieces, UI).

## 4. Clipping and viewports

| Concept | Where |
|---|---|
| Cohen–Sutherland line clipping (`raster::clipLineCohenSutherland`) | Office floor grout clipped to the floor area and sun rays clipped to the window pane; corridor ceiling grid and window glare streaks; chess-room radiating floor lines; auditorium spotlight beam edges |
| BGI viewport clipping (`setviewport(..., 1)` via `Renderer::setViewport`) | Chess move-history list: rows scroll inside a viewport and the partly hidden top row is clipped |
| Window-to-viewport coordinate mapping | Chess board: `(file, rank)` ↔ screen pixels (`squareTopLeft`, `squareAt` in `ChessMatchScene.cpp`) |

## 5. Transformations (homogeneous 3×3 matrices, `Matrix3`)

| Transform | Where |
|---|---|
| **Translation** | Player/NPC movement; the moving chess piece glides between squares along an arc; clouds and birds; registration ID cards slide in; invalid-submit shake; result cards slide up; trophy/certificate hand-over in the ceremony |
| **Scaling** | Button hover effect (scaling about the centre); scene-transition diamond; chessboard zoom-in intro; captured piece shrinks away; end-of-game banner, result ribbon and ceremony banner pop in (`easeOutBack`); door leaves swing (scaling about the hinge); chess-room zoom to the board; office arrow pulse; perspective depth scaling of characters |
| **Rotation about a pivot** `T(c)·R(θ)·T(−c)` | Campus sun rays and palm fronds; office clock hands (real local time) and hour ticks; ceiling fans in office and C Lab; office plant leaves; rocking knight logo; confetti; menu floating pieces; result-screen light rays and laurel leaves; ceremony glory rays and spotlight cans; transition diamond |
| **Composite** | Chess pieces `T(x,y)·R(θ)·S(k)` (`PieceRenderer.cpp`); ceiling fan blade `T(hub)·S(1, 0.22)·R(θ)` (rotation then a vertical squash for the oblique view); rubber stamp `T(c)·R(θ)·S(s)`; laurel leaf `T·S·T·R` |

## 6. Projection and 3D illusion

* **Perspective projection:** main-menu chessboard floor, `x' = cx + f·X/Z`, `y' = horizon + f·1/Z`.
* **Oblique projection:** buildings and furniture show a front face plus a side/top face offset by a
  fixed depth vector (campus main building, Information Office annex, desks, nameboard).
* **One-point perspective rooms:** floors and walls converge to a vanishing point (office, corridor,
  C Lab, auditorium).
* **Depth scaling:** `Character::depthScale(y)` makes characters smaller when farther away.
* **Painter's algorithm:** characters and props sorted by ground y before drawing.

## 7. Animation techniques

| Technique | Where |
|---|---|
| Double buffering | `Renderer::beginFrame/endFrame` (`setactivepage` / `setvisualpage`) |
| Frame-based, time-scaled animation | All `update(dt)` functions; 60 FPS frame limiter in `Game::run` |
| Procedural skeletal animation | `Character` walk cycle (sine-driven limbs), sitting interpolation, poses |
| Easing curves | `easeInOut`, `easeOutBack` (`Transform2D.cpp`) |
| Particle systems | `ParticleSystem`: confetti (rotated quads), fireworks, sparkles, fountain droplets (parabolic motion) |
| Typewriter text | `DialogueManager` |
| Sine-wave deformation | Waving flag on campus, fountain ripples |
| Scene transitions | Rotating, scaling diamond in `GameStateManager::renderTransition` |
| Image caching (bit-block transfer) | `CachedImage` (`getimage` / `putimage`) for every static background |

## 8. Collision detection

`CollisionManager`: characters are circles at their feet, obstacles are axis-aligned
rectangles; circle–AABB test by clamping; movement resolved per axis so characters slide along
walls; character–character separation with a flattened ellipse footprint. Press **F1** in game
to see all collision boxes.
