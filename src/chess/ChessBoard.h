// ============================================================================
//  ChessBoard.h  -  The complete state of a chess position.
//
//  A ChessBoard knows WHERE the pieces are and the extra bookkeeping that
//  FEN describes (side to move, castling rights, en-passant square, clocks).
//  It does NOT know the rules of movement - that is ChessRulesEngine's job.
// ============================================================================
#ifndef SIU_CHESS_BOARD_H
#define SIU_CHESS_BOARD_H

#include <string>
#include "ChessTypes.h"

namespace chess {

class ChessBoard {
public:
    // Castling-right bits (stored together in one int).
    enum CastleRight {
        CASTLE_WHITE_KING  = 1,   // White O-O   (K in FEN)
        CASTLE_WHITE_QUEEN = 2,   // White O-O-O (Q in FEN)
        CASTLE_BLACK_KING  = 4,   // Black O-O   (k in FEN)
        CASTLE_BLACK_QUEEN = 8,   // Black O-O-O (q in FEN)
        CASTLE_ALL         = 15
    };

    static const char* const START_FEN;

    ChessBoard();                       // constructs the standard start position

    // --- Setup ------------------------------------------------------------
    void clear();                       // empty board, White to move, no rights
    void setStartPosition();
    bool loadFEN(const std::string& fen);   // false (board unchanged) if invalid
    std::string toFEN() const;

    // --- Squares ----------------------------------------------------------
    Piece at(int sq) const { return squares_[sq]; }
    void  setPiece(int sq, const Piece& p) { squares_[sq] = p; }
    void  clearSquare(int sq) { squares_[sq] = Piece(); }

    // --- State fields -----------------------------------------------------
    Color sideToMove() const       { return sideToMove_; }
    void  setSideToMove(Color c)   { sideToMove_ = c; }

    int   castlingRights() const   { return castling_; }
    bool  hasCastlingRight(int right) const { return (castling_ & right) != 0; }
    void  setCastlingRights(int r) { castling_ = r & CASTLE_ALL; }

    int   enPassantSquare() const  { return epSquare_; }   // -1 if none
    void  setEnPassantSquare(int sq) { epSquare_ = sq; }

    int   halfmoveClock() const    { return halfmoveClock_; }
    void  setHalfmoveClock(int n)  { halfmoveClock_ = n; }

    int   fullmoveNumber() const   { return fullmoveNumber_; }
    void  setFullmoveNumber(int n) { fullmoveNumber_ = n; }

    // --- Repetition -------------------------------------------------------
    // Identity of the position for the repetition rules: piece placement,
    // side to move, castling rights, and the en-passant square ONLY when an
    // en-passant capture is actually legal (FIDE article 9.2.3).
    std::string repetitionKey() const;

    // Piece placement field of FEN, e.g. "rnbqkbnr/pppppppp/8/...".
    std::string placementFEN() const;

    // Debug helper: 8 text lines showing the board, rank 8 at the top.
    std::string toAscii() const;

private:
    std::string castlingFEN() const;
    void removeImpossibleCastlingRights();

    Piece squares_[64];
    Color sideToMove_;
    int   castling_;
    int   epSquare_;
    int   halfmoveClock_;
    int   fullmoveNumber_;
};

} // namespace chess

#endif // SIU_CHESS_BOARD_H
