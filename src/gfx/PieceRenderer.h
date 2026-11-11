// ============================================================================
//  PieceRenderer.h - vector (polygon) drawings of the six Staunton chess
//  pieces.
//
//  Each piece is modelled once in a local coordinate system (x in [-50,50],
//  base at y = 0, top at about y = -100). To draw it, every vertex is mapped to
//  the screen with one composite matrix:
//        M = T(x, y) * R(angle) * S(size / 110)
//  so the same model is reused for board pieces, captured-piece icons,
//  animated (translated) moves and spinning menu decorations.
// ============================================================================
#pragma once
#include "chess/ChessTypes.h"

class Renderer;

namespace pieces {

// Draws a piece whose base center is at (x, baseY). `size` is roughly the
// height of the square it stands on; `angle` rotates around the base point.
void draw(Renderer& r, chess::PieceType type, bool white, float x, float baseY, float size, float angle = 0.0f);
// Single-color silhouette (used for shadows / decorations).
void silhouette(Renderer& r, chess::PieceType type, int color, float x, float baseY, float size, float angle = 0.0f);
// Material value used for the "+N" advantage display.
int value(chess::PieceType type);

} // namespace pieces
