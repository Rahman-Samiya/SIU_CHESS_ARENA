// ============================================================================
//  ChessRulesEngine.h  -  The laws of chess.
//
//  A stateless class (all methods static): give it a ChessBoard and it
//  answers questions such as "which moves are legal?", "is this square
//  attacked?" or "what does the position look like after this move?".
//
//  Move generation strategy (simple and easy to verify):
//    1. generate PSEUDO-legal moves (moves that follow each piece's movement
//       pattern but may leave the own king in check);
//    2. for each one, play it on a copy of the board and keep it only if the
//       mover's king is not attacked afterwards.
//  This automatically handles pins, check evasion and "king walks into
//  check". Correctness is verified with perft (see tests/chess_tests.cpp).
// ============================================================================
#ifndef SIU_CHESS_RULES_ENGINE_H
#define SIU_CHESS_RULES_ENGINE_H

#include <string>
#include <vector>
#include "ChessTypes.h"
#include "ChessBoard.h"

namespace chess {

class ChessRulesEngine {
public:
    // --- Move generation --------------------------------------------------
    // All legal moves for the side to move (out is cleared first).
    static void generateLegalMoves(const ChessBoard& b, std::vector<Move>& out);

    // Legal moves of the piece standing on 'sq' (empty if that piece does not
    // belong to the side to move).
    static void legalMovesFrom(const ChessBoard& b, int sq, std::vector<Move>& out);

    // True if the side to move has at least one legal move.
    static bool hasAnyLegalMove(const ChessBoard& b);

    // Finds the legal move from->to (with the given promotion piece, if the
    // move is a promotion). Returns false if no such legal move exists.
    static bool findLegalMove(const ChessBoard& b, int from, int to,
                              PieceType promotion, Move& out);

    // --- Attack / check queries -------------------------------------------
    static bool isSquareAttacked(const ChessBoard& b, int sq, Color byColor);
    static bool isInCheck(const ChessBoard& b, Color c);
    static int  findKing(const ChessBoard& b, Color c);      // -1 if absent

    // --- Making moves -----------------------------------------------------
    // Plays a move on the board. The move must come from the generator
    // (applyMove trusts it). Updates every piece of FEN state.
    static void applyMove(ChessBoard& b, const Move& m);

    // --- Game-end helpers -------------------------------------------------
    static bool isCheckmate(const ChessBoard& b);
    static bool isStalemate(const ChessBoard& b);
    // Dead positions recognised: K v K, K+minor v K, and positions where all
    // remaining minor pieces are bishops standing on squares of one colour
    // (which includes K+B v K+B with same-coloured bishops).
    static bool isInsufficientMaterial(const ChessBoard& b);

    // --- Testing / notation -----------------------------------------------
    // Counts leaf nodes of the legal move tree to the given depth.
    static unsigned long long perft(const ChessBoard& b, int depth);

    // Standard Algebraic Notation of 'm' played in position 'before'.
    static std::string toSAN(const ChessBoard& before, const Move& m);

private:
    static void generatePseudoMoves(const ChessBoard& b, std::vector<Move>& out, int onlyFrom);
    static void addPawnMoves(const ChessBoard& b, int sq, std::vector<Move>& out);
    static void addStepMoves(const ChessBoard& b, int sq, const int (*deltas)[2], int count,
                             std::vector<Move>& out);
    static void addSlideMoves(const ChessBoard& b, int sq, const int (*dirs)[2], int count,
                              std::vector<Move>& out);
    static void addCastlingMoves(const ChessBoard& b, int sq, std::vector<Move>& out);
    static void addMove(const ChessBoard& b, int from, int to, int flags, PieceType promo,
                        std::vector<Move>& out);
    static bool leavesKingSafe(const ChessBoard& b, const Move& m);
};

} // namespace chess

#endif // SIU_CHESS_RULES_ENGINE_H
