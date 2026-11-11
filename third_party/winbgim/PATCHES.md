# WinBGIm patches

Source: WinBGIm 6.0/6.1 (August 2004) by Grant Macklem, Gregory Schmelter, Alan Schmidt,
Ivan Stashak and Michael Main, University of Colorado at Boulder,
<https://www.cs.colorado.edu/~main/bgi/source/>.

The files are unchanged except for the following fixes, each marked in the code with a
`SIU CHESS ARENA patch` comment. `bgi.cxx` (a compiler wrapper program) and the makefile
were not copied.

| File | Change | Why |
|---|---|---|
| `text.cxx` – `outtext`, `outtextxy` | `SetBkMode(hDC, TRANSPARENT)` before `TextOut` | Text was drawn on an opaque rectangle of the background colour. |
| `text.cxx` – `set_font` | `(double)` cast in the `setusercharsize` scale computation | `t_scale` is `int[4]`; integer division turned every scale below 1.0 into 0, so all text below 32 px was drawn at the default size. |
| `text.cxx` – `set_font` | Fonts are cached (48 entries, keyed by font/height/width/direction) | The original created a new `HFONT` on every call and never deleted it, leaking GDI handles (the program would eventually stop drawing text). Caching also removes the cost of `CreateFont` each time the size changes. |
| `text.cxx` – `set_font` | `ANTIALIASED_QUALITY` instead of `DEFAULT_QUALITY` | Smoother text. |
| `text.cxx` – font table | `BOLD_FONT` uses face `"Arial"` (bold weight) | The original face name `"Courier New Bold"` does not exist, so Windows substituted a random font. |
| `misc.cxx` – `CreateNewPen` | Solid pens are cached (128 entries, keyed by colour and thickness) and one pen is selected into every page DC | The original created and deleted a geometric pen per page on every `setcolor`/`setlinestyle` call, which dominated the cost of drawing many differently coloured shapes per frame. Dashed/dotted styles still use the original code path. |
| `misc.cxx` – `setfillstyle` | `SOLID_FILL` brushes are cached by colour (128 entries); cached brushes are never deleted when replaced | Same reason: a brush was created and destroyed on every call. Note: `graphdefaults()` and `setfillpattern()` still delete the selected pen/brush; the game only calls `graphdefaults()` once at start-up (inside `initwindow`) and never calls `setfillpattern()`. |
| `winbgitypes.h` | `MAX_PAGES` 4 → 2 | `setcolor()` creates one pen per page. The game uses exactly two pages (front/back buffer), so this halves the cost of every colour change. |
| `winbgi.cxx` – `setactivepage`, `setvisualpage` | `page > MAX_PAGES` → `page >= MAX_PAGES` | Off-by-one: page `MAX_PAGES` would index past the end of the DC array. |

The library is compiled for 32-bit (`-m32`) because `drawing.cxx` stores a pointer with
`SetWindowLong`, which is only pointer-sized on 32-bit Windows.
