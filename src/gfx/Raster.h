// ============================================================================
//  Raster.h - Classic scan-conversion algorithms implemented manually.
//
//  These routines only use putpixel()/getpixel() (and bar() for horizontal
//  spans) from graphics.h; the geometry itself is computed here so that the
//  algorithms can be explained in the viva:
//
//    lineDDA              - Digital Differential Analyzer line
//    lineBresenham        - integer-only Bresenham line (all octants)
//    circleMidpoint       - midpoint circle, 8-way symmetry
//    fillCircleMidpoint   - midpoint circle filled with horizontal spans
//    ellipseMidpoint      - midpoint ellipse (region 1 / region 2)
//    fillPolygonScanline  - edge-table / active-edge scan-line polygon fill
//    boundaryFill4        - 4-connected boundary fill (explicit stack)
//    floodFill4           - 4-connected flood fill (explicit stack)
//    clipLineCohenSutherland - Cohen-Sutherland outcode line clipping
//
//  All coordinates are absolute screen coordinates.
// ============================================================================
#pragma once
#include "gfx/Transform2D.h"
#include <vector>

namespace raster {

void lineDDA(int x1, int y1, int x2, int y2, int color);
void lineBresenham(int x1, int y1, int x2, int y2, int color);
// Bresenham line with a square brush of the given thickness.
void thickLineBresenham(int x1, int y1, int x2, int y2, int thickness, int color);

void circleMidpoint(int xc, int yc, int r, int color);
void fillCircleMidpoint(int xc, int yc, int r, int color);
void ellipseMidpoint(int xc, int yc, int rx, int ry, int color);

void fillPolygonScanline(const std::vector<Vec2>& pts, int color);

void boundaryFill4(int x, int y, int fillColor, int boundaryColor, int maxPixels = 60000);
void floodFill4(int x, int y, int newColor, int maxPixels = 60000);

// Clips the segment against the rectangle. Returns false if fully outside.
bool clipLineCohenSutherland(float& x1, float& y1, float& x2, float& y2,
                             float xmin, float ymin, float xmax, float ymax);

// Draws a horizontal span [x1,x2] on row y (helper used by the fills).
void hspan(int x1, int x2, int y, int color);

} // namespace raster
