// ============================================================================
//  chess_tests.cpp  -  Self-contained test runner for the SIU Chess Arena
//  logic engine (no test framework required).
//
//  Every test prints PASS or FAIL; a summary is printed at the end and the
//  process exits with code 1 if anything failed.
// ============================================================================
#include "chess/ChessTypes.h"
#include "chess/ChessBoard.h"
#include "chess/ChessRulesEngine.h"
#include "chess/ChessGameController.h"

#include <cstdio>
#include <ctime>
#include <string>
#include <vector>
#include <sstream>

using namespace chess;

// ---------------------------------------------------------------------------
// Minimal test framework
// ---------------------------------------------------------------------------
static int g_checksFailedInTest = 0;
static int g_testsPassed = 0;
static int g_testsFailed = 0;

#define CHECK(cond)                                                            \
    do {                                                                       \
        if (!(cond)) {                                                         \
            ++g_checksFailedInTest;                                            \
            std::printf("    check failed: %s  (line %d)\n", #cond, __LINE__); \
        }                                                                      \
    } while (0)

#define CHECK_EQ(a, b)                                                         \
    do {                                                                       \
        if (!((a) == (b))) {                                                   \
            ++g_checksFailedInTest;                                            \
            std::ostringstream os_;                                            \
            os_ << "got [" << (a) << "] expected [" << (b) << "]";             \
            std::printf("    check failed: %s == %s  %s (line %d)\n", #a, #b,  \
                        os_.str().c_str(), __LINE__);                          \
        }                                                                      \
    } while (0)

typedef void (*TestFn)();

static void runTest(const char* name, TestFn fn)
{
    g_checksFailedInTest = 0;
    std::clock_t t0 = std::clock();
    fn();
    double ms = 1000.0 * double(std::clock() - t0) / CLOCKS_PER_SEC;
    if (g_checksFailedInTest == 0) {
        ++g_testsPassed;
        std::printf("[PASS] %s (%.0f ms)\n", name, ms);
    } else {
        ++g_testsFailed;
        std::printf("[FAIL] %s\n", name);
    }
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
static int sq(const char* name) { return parseSquare(name); }

static ChessBoard boardFromFEN(const char* fen)
{
    ChessBoard b;
    bool ok = b.loadFEN(fen);
    if (!ok) std::printf("    (could not load FEN %s)\n", fen);
    CHECK(ok);
    return b;
}

static int countMovesFrom(const ChessBoard& b, const char* from)
{
    std::vector<Move> moves;
    ChessRulesEngine::legalMovesFrom(b, sq(from), moves);
    return static_cast<int>(moves.size());
}

static bool hasMove(const ChessBoard& b, const char* from, const char* to)
{
    std::vector<Move> moves;
    ChessRulesEngine::legalMovesFrom(b, sq(from), moves);
    for (size_t i = 0; i < moves.size(); ++i)
        if (moves[i].to == sq(to)) return true;
    return false;
}

static bool controllerHasMove(const ChessGameController& g, const char* from, const char* to)
{
    std::vector<Move> moves;
    g.legalMovesFrom(sq(from), moves);
    for (size_t i = 0; i < moves.size(); ++i)
        if (moves[i].to == sq(to)) return true;
    return false;
}

// Plays a move in coordinate notation ("e2e4", "e7e8q") on a controller.
static ChessGameController::MoveStatus play(ChessGameController& g, const std::string& mv)
{
    PieceType promo = NONE;
    if (mv.size() == 5) promo = charToPiece(mv[4]).type;
    return g.tryMove(parseSquare(mv.substr(0, 2)), parseSquare(mv.substr(2, 2)), promo);
}

static bool playAll(ChessGameController& g, const char* const* moves, int n)
{
    for (int i = 0; i < n; ++i) {
        if (play(g, moves[i]) != ChessGameController::MOVE_OK) {
            std::printf("    move %s was rejected\n", moves[i]);
            return false;
        }
    }
    return true;
}

static void checkPerft(const char* fen, const unsigned long long* expected, int maxDepth)
{
    ChessBoard b = boardFromFEN(fen);
    for (int d = 1; d <= maxDepth; ++d) {
        unsigned long long n = ChessRulesEngine::perft(b, d);
        std::printf("    perft(%d) = %llu (expected %llu)%s\n", d, n, expected[d - 1],
                    n == expected[d - 1] ? "" : "  <-- MISMATCH");
        CHECK(n == expected[d - 1]);
    }
}

// ---------------------------------------------------------------------------
// Basic setup / FEN
// ---------------------------------------------------------------------------
static void testSquareHelpers()
{
    CHECK_EQ(makeSquare(0, 0), 0);
    CHECK_EQ(makeSquare(7, 0), 7);
    CHECK_EQ(makeSquare(0, 7), 56);
    CHECK_EQ(makeSquare(7, 7), 63);
    CHECK_EQ(squareName(28), std::string("e4"));
    CHECK_EQ(parseSquare("e4"), 28);
    CHECK_EQ(fileOf(sq("e4")), 4);
    CHECK_EQ(rankOf(sq("e4")), 3);
    CHECK_EQ(std::string(reasonToString(REASON_THREEFOLD)), std::string("Threefold repetition"));
    CHECK_EQ(std::string(reasonToString(REASON_TIMEOUT)), std::string("Time forfeit"));
}

static void testInitialSetup()
{
    ChessBoard b;
    b.setStartPosition();
    int pieces = 0;
    for (int i = 0; i < 64; ++i) if (!b.at(i).empty()) ++pieces;
    CHECK_EQ(pieces, 32);
    CHECK(b.at(sq("e1")) == Piece(KING, WHITE));
    CHECK(b.at(sq("d1")) == Piece(QUEEN, WHITE));
    CHECK(b.at(sq("a1")) == Piece(ROOK, WHITE));
    CHECK(b.at(sq("b1")) == Piece(KNIGHT, WHITE));
    CHECK(b.at(sq("c1")) == Piece(BISHOP, WHITE));
    CHECK(b.at(sq("e8")) == Piece(KING, BLACK));
    CHECK(b.at(sq("d8")) == Piece(QUEEN, BLACK));
    CHECK(b.at(sq("h8")) == Piece(ROOK, BLACK));
    for (int f = 0; f < 8; ++f) {
        CHECK(b.at(makeSquare(f, 1)) == Piece(PAWN, WHITE));
        CHECK(b.at(makeSquare(f, 6)) == Piece(PAWN, BLACK));
    }
    CHECK(b.sideToMove() == WHITE);
    CHECK_EQ(b.toFEN(), std::string(ChessBoard::START_FEN));
    std::vector<Move> moves;
    ChessRulesEngine::generateLegalMoves(b, moves);
    CHECK_EQ(moves.size(), 20u);
}

static void testFENRoundTrip()
{
    const char* fens[] = {
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        "rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq e6 0 2",
        "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
    };
    for (int i = 0; i < 3; ++i) {
        ChessBoard b = boardFromFEN(fens[i]);
        CHECK_EQ(b.toFEN(), std::string(fens[i]));
    }
    ChessBoard b;
    CHECK(!b.loadFEN("not a fen"));
    CHECK(!b.loadFEN("8/8/8/8/8/8/8/8 w - - 0 1"));            // no kings
    CHECK(!b.loadFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP w KQkq - 0 1")); // 7 ranks
    CHECK_EQ(b.toFEN(), std::string(ChessBoard::START_FEN));   // unchanged on failure
}

// ---------------------------------------------------------------------------
// Perft
// ---------------------------------------------------------------------------
static void testPerftStart()
{
    const unsigned long long e[] = { 20ULL, 400ULL, 8902ULL, 197281ULL };
    checkPerft("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", e, 4);
}
static void testPerftKiwipete()
{
    const unsigned long long e[] = { 48ULL, 2039ULL, 97862ULL };
    checkPerft("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", e, 3);
}
static void testPerftPosition3()
{
    const unsigned long long e[] = { 14ULL, 191ULL, 2812ULL, 43238ULL };
    checkPerft("8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", e, 4);
}
static void testPerftPosition4()
{
    const unsigned long long e[] = { 6ULL, 264ULL, 9467ULL };
    checkPerft("r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", e, 3);
}
static void testPerftPosition5()
{
    const unsigned long long e[] = { 44ULL, 1486ULL, 62379ULL };
    checkPerft("rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", e, 3);
}

// ---------------------------------------------------------------------------
// Piece movement
// ---------------------------------------------------------------------------
static void testPieceMovement()
{
    // Kings on a2 / h7 stay out of the way of a piece on d4.
    CHECK_EQ(countMovesFrom(boardFromFEN("8/7k/8/8/3N4/8/K7/8 w - - 0 1"), "d4"), 8);
    CHECK_EQ(countMovesFrom(boardFromFEN("8/7k/8/8/3B4/8/K7/8 w - - 0 1"), "d4"), 13);
    CHECK_EQ(countMovesFrom(boardFromFEN("8/7k/8/8/3R4/8/K7/8 w - - 0 1"), "d4"), 14);
    CHECK_EQ(countMovesFrom(boardFromFEN("8/7k/8/8/3Q4/8/K7/8 w - - 0 1"), "d4"), 27);
    CHECK_EQ(countMovesFrom(boardFromFEN("7k/8/8/8/4K3/8/8/8 w - - 0 1"), "e4"), 8);
    // Knight in the corner has only 2 moves.
    CHECK_EQ(countMovesFrom(boardFromFEN("7k/8/8/8/8/8/8/N3K3 w - - 0 1"), "a1"), 2);

    // Pawns: double push from the start, single push otherwise, blocked by
    // a piece in front, diagonal captures only onto enemy pieces.
    ChessBoard start;
    CHECK_EQ(countMovesFrom(start, "e2"), 2);
    ChessBoard p = boardFromFEN("4k3/8/8/8/3p1p2/4P3/8/4K3 w - - 0 1");
    CHECK_EQ(countMovesFrom(p, "e3"), 3);           // e4, xd4, xf4
    CHECK(hasMove(p, "e3", "d4"));
    CHECK(hasMove(p, "e3", "f4"));
    CHECK(!hasMove(p, "e3", "e5"));
    ChessBoard blocked = boardFromFEN("4k3/8/8/8/8/4n3/4P3/4K3 w - - 0 1");
    CHECK_EQ(countMovesFrom(blocked, "e2"), 0);
    // Slider blocked by own piece and capturing an enemy piece.
    ChessBoard r = boardFromFEN("4k3/8/8/3p4/8/8/3R4/K2N4 w - - 0 1");
    CHECK(hasMove(r, "d2", "d5"));                  // capture
    CHECK(!hasMove(r, "d2", "d6"));                 // cannot jump over
    CHECK(!hasMove(r, "d2", "d1"));                 // own knight
}

// ---------------------------------------------------------------------------
// Illegal move rejection
// ---------------------------------------------------------------------------
static void testIllegalMoves()
{
    // Moving into check: rook on a2 controls the 2nd rank.
    ChessBoard b = boardFromFEN("4k3/8/8/8/8/8/r7/4K3 w - - 0 1");
    CHECK(!hasMove(b, "e1", "e2"));
    CHECK(!hasMove(b, "e1", "d2"));
    CHECK(hasMove(b, "e1", "d1"));

    // Pinned bishop on e2 cannot move at all.
    ChessBoard pin = boardFromFEN("4k3/4r3/8/8/8/8/4B3/4K3 w - - 0 1");
    CHECK_EQ(countMovesFrom(pin, "e2"), 0);
    // A pinned rook may still move along the pin line.
    ChessBoard pinR = boardFromFEN("4k3/4r3/8/8/8/8/4R3/4K3 w - - 0 1");
    CHECK_EQ(countMovesFrom(pinR, "e2"), 5);        // e3..e7

    // In check, only moves that answer the check are legal.
    ChessBoard chk = boardFromFEN("4k3/8/8/8/8/8/3PPP2/r3K3 w - - 0 1");
    std::vector<Move> moves;
    ChessRulesEngine::generateLegalMoves(chk, moves);
    CHECK(moves.empty());                            // back-rank mate
    CHECK(ChessRulesEngine::isCheckmate(chk));

    // Controller: wrong colour and nonsense moves rejected.
    ChessGameController g;
    CHECK(play(g, "e7e5") == ChessGameController::MOVE_ILLEGAL);   // Black piece, White's turn
    CHECK(play(g, "e2e5") == ChessGameController::MOVE_ILLEGAL);
    CHECK(play(g, "e3e4") == ChessGameController::MOVE_ILLEGAL);   // empty square
    CHECK(g.tryMove(-1, 99) == ChessGameController::MOVE_ILLEGAL);
    CHECK(play(g, "e2e4") == ChessGameController::MOVE_OK);
    CHECK(play(g, "d2d4") == ChessGameController::MOVE_ILLEGAL);   // White again
    CHECK_EQ(g.moveHistory().size(), 1u);
}

// ---------------------------------------------------------------------------
// Game results
// ---------------------------------------------------------------------------
static void testFoolsMate()
{
    ChessGameController g;
    const char* moves[] = { "f2f3", "e7e5", "g2g4", "d8h4" };
    CHECK(playAll(g, moves, 4));
    CHECK(g.isGameOver());
    CHECK(g.result() == RESULT_BLACK_WINS);
    CHECK(g.reason() == REASON_CHECKMATE);
    CHECK(g.inCheck());
    CHECK_EQ(g.sanHistory().back(), std::string("Qh4#"));
    CHECK(play(g, "e2e4") == ChessGameController::MOVE_GAME_OVER);
}

static void testStalemate()
{
    ChessBoard s = boardFromFEN("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1");
    CHECK(ChessRulesEngine::isStalemate(s));
    CHECK(!ChessRulesEngine::isCheckmate(s));

    ChessGameController g;
    CHECK(g.startFromFEN("7k/8/6K1/8/8/8/8/5Q2 w - - 0 1"));
    CHECK(play(g, "f1f7") == ChessGameController::MOVE_OK);
    CHECK(g.result() == RESULT_DRAW);
    CHECK(g.reason() == REASON_STALEMATE);
    CHECK(!g.inCheck());
}

// ---------------------------------------------------------------------------
// Castling
// ---------------------------------------------------------------------------
static void testCastling()
{
    // Both sides allowed.
    ChessBoard b = boardFromFEN("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
    CHECK(hasMove(b, "e1", "g1"));
    CHECK(hasMove(b, "e1", "c1"));

    // Through check (f1 attacked) -> no O-O; O-O-O fine.
    b = boardFromFEN("4kr2/8/8/8/8/8/8/R3K2R w KQ - 0 1");
    CHECK(!hasMove(b, "e1", "g1"));
    CHECK(hasMove(b, "e1", "c1"));
    // Into check (g1 attacked).
    b = boardFromFEN("1k4r1/8/8/8/8/8/8/R3K2R w KQ - 0 1");
    CHECK(!hasMove(b, "e1", "g1"));
    CHECK(hasMove(b, "e1", "c1"));
    // Out of check.
    b = boardFromFEN("4r1k1/8/8/8/8/8/8/R3K2R w KQ - 0 1");
    CHECK(!hasMove(b, "e1", "g1"));
    CHECK(!hasMove(b, "e1", "c1"));
    // d1 attacked -> no O-O-O; b1 attacked does NOT matter.
    b = boardFromFEN("3rk3/8/8/8/8/8/8/R3K2R w KQ - 0 1");
    CHECK(!hasMove(b, "e1", "c1"));
    CHECK(hasMove(b, "e1", "g1"));
    b = boardFromFEN("1r2k3/8/8/8/8/8/8/R3K2R w KQ - 0 1");
    CHECK(hasMove(b, "e1", "c1"));
    // Piece in between (b1 knight) blocks O-O-O.
    b = boardFromFEN("4k3/8/8/8/8/8/8/RN2K2R w KQ - 0 1");
    CHECK(!hasMove(b, "e1", "c1"));

    // Castling actually moves the rook.
    ChessGameController g;
    CHECK(g.startFromFEN("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1"));
    CHECK(play(g, "e1g1") == ChessGameController::MOVE_OK);
    CHECK(g.board().at(sq("f1")) == Piece(ROOK, WHITE));
    CHECK(g.board().at(sq("g1")) == Piece(KING, WHITE));
    CHECK(g.board().at(sq("h1")).empty());
    CHECK(play(g, "e8c8") == ChessGameController::MOVE_OK);
    CHECK(g.board().at(sq("d8")) == Piece(ROOK, BLACK));
    CHECK(g.board().at(sq("c8")) == Piece(KING, BLACK));
    CHECK_EQ(g.board().toFEN(), std::string("2kr3r/8/8/8/8/8/8/R4RK1 w - - 2 2"));

    // King moved and came back: rights are gone.
    g.startFromFEN("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
    const char* kingWalk[] = { "e1e2", "e8e7", "e2e1", "e7e8" };
    CHECK(playAll(g, kingWalk, 4));
    CHECK(!controllerHasMove(g, "e1", "g1"));
    CHECK(!controllerHasMove(g, "e1", "c1"));

    // Rook moved and came back: only that side's right is gone.
    g.startFromFEN("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
    const char* rookWalk[] = { "h1h2", "a8a7", "h2h1", "a7a8" };
    CHECK(playAll(g, rookWalk, 4));
    CHECK(!controllerHasMove(g, "e1", "g1"));
    CHECK(controllerHasMove(g, "e1", "c1"));
    CHECK_EQ(g.board().castlingRights(),
             int(ChessBoard::CASTLE_WHITE_QUEEN | ChessBoard::CASTLE_BLACK_KING));

    // Rook captured on its home square removes that right.
    g.startFromFEN("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
    CHECK(play(g, "a1a8") == ChessGameController::MOVE_OK);
    CHECK_EQ(g.board().castlingRights(), int(ChessBoard::CASTLE_WHITE_KING | ChessBoard::CASTLE_BLACK_KING));
}

// ---------------------------------------------------------------------------
// En passant
// ---------------------------------------------------------------------------
static void testEnPassant()
{
    ChessGameController g;
    const char* moves[] = { "e2e4", "a7a6", "e4e5", "d7d5" };
    CHECK(playAll(g, moves, 4));
    CHECK_EQ(g.board().enPassantSquare(), sq("d6"));
    CHECK(controllerHasMove(g, "e5", "d6"));
    CHECK(g.isPromotionMove(sq("e5"), sq("d6")) == false);
    CHECK(play(g, "e5d6") == ChessGameController::MOVE_OK);
    CHECK(g.lastMove().isEnPassant());
    CHECK(g.board().at(sq("d5")).empty());                 // captured pawn removed
    CHECK(g.board().at(sq("d6")) == Piece(PAWN, WHITE));
    CHECK_EQ(g.capturedBy(WHITE).size(), 1u);
    CHECK_EQ(g.sanHistory().back(), std::string("exd6"));

    // Not available if not taken immediately.
    g.reset();
    const char* late[] = { "e2e4", "a7a6", "e4e5", "d7d5", "h2h3", "h7h6" };
    CHECK(playAll(g, late, 6));
    CHECK(!controllerHasMove(g, "e5", "d6"));
    CHECK(play(g, "e5d6") == ChessGameController::MOVE_ILLEGAL);

    // En passant that would expose the king (horizontal pin) is illegal.
    ChessBoard pinned = boardFromFEN("8/8/8/KPp4r/8/8/8/7k w - c6 0 1");
    CHECK(!hasMove(pinned, "b5", "c6"));
}

// ---------------------------------------------------------------------------
// Promotion
// ---------------------------------------------------------------------------
static void testPromotion()
{
    ChessGameController g;
    CHECK(g.startFromFEN("8/P6k/8/8/8/8/8/K7 w - - 0 1"));
    CHECK(g.isPromotionMove(sq("a7"), sq("a8")));
    CHECK(play(g, "a7a8") == ChessGameController::MOVE_NEEDS_PROMOTION);
    CHECK(g.board().at(sq("a7")) == Piece(PAWN, WHITE));   // nothing changed
    CHECK(g.tryMove(sq("a7"), sq("a8"), KING) == ChessGameController::MOVE_ILLEGAL);
    CHECK(play(g, "a7a8q") == ChessGameController::MOVE_OK);
    CHECK(g.board().at(sq("a8")) == Piece(QUEEN, WHITE));
    CHECK(g.undo());
    CHECK(play(g, "a7a8n") == ChessGameController::MOVE_OK);
    CHECK(g.board().at(sq("a8")) == Piece(KNIGHT, WHITE));
    CHECK_EQ(g.sanHistory().back(), std::string("a8=N"));

    // Capture-promotion by Black.
    ChessGameController h;
    CHECK(h.startFromFEN("4k3/8/8/8/8/8/p7/1R2K3 b - - 0 1"));
    CHECK(play(h, "a2b1") == ChessGameController::MOVE_NEEDS_PROMOTION);
    CHECK(play(h, "a2b1q") == ChessGameController::MOVE_OK);
    CHECK(h.board().at(sq("b1")) == Piece(QUEEN, BLACK));
    CHECK_EQ(h.sanHistory().back(), std::string("axb1=Q+"));
    CHECK_EQ(h.capturedBy(BLACK).size(), 1u);
    CHECK(h.capturedBy(BLACK)[0] == Piece(ROOK, WHITE));
}

// ---------------------------------------------------------------------------
// Draw rules
// ---------------------------------------------------------------------------
static void testThreefold()
{
    ChessGameController g;
    const char* moves[] = { "g1f3", "g8f6", "f3g1", "f6g8", "g1f3", "g8f6", "f3g1" };
    CHECK(playAll(g, moves, 7));
    CHECK(!g.isGameOver());
    CHECK(play(g, "f6g8") == ChessGameController::MOVE_OK);
    CHECK(g.result() == RESULT_DRAW);
    CHECK(g.reason() == REASON_THREEFOLD);
    // Undo cancels the draw.
    CHECK(g.undo());
    CHECK(!g.isGameOver());
}

static void testFiftyMove()
{
    ChessGameController g;
    CHECK(g.startFromFEN("4k3/8/8/8/8/8/8/R3K3 w - - 99 60"));
    CHECK(!g.isGameOver());
    CHECK(play(g, "a1a2") == ChessGameController::MOVE_OK);
    CHECK_EQ(g.board().halfmoveClock(), 100);
    CHECK(g.result() == RESULT_DRAW);
    CHECK(g.reason() == REASON_FIFTY_MOVE);

    // A pawn move resets the counter instead.
    CHECK(g.startFromFEN("4k3/8/8/8/8/8/P7/4K3 w - - 99 60"));
    CHECK(play(g, "a2a3") == ChessGameController::MOVE_OK);
    CHECK(!g.isGameOver());
    CHECK_EQ(g.board().halfmoveClock(), 0);
}

static void testInsufficientMaterial()
{
    CHECK(ChessRulesEngine::isInsufficientMaterial(boardFromFEN("4k3/8/8/8/8/8/8/4K3 w - - 0 1")));
    CHECK(ChessRulesEngine::isInsufficientMaterial(boardFromFEN("4k3/8/8/8/8/8/8/2B1K3 w - - 0 1")));
    CHECK(ChessRulesEngine::isInsufficientMaterial(boardFromFEN("4k3/8/8/8/8/8/8/1N2K3 w - - 0 1")));
    // c1 and f8 are both dark squares.
    CHECK(ChessRulesEngine::isInsufficientMaterial(boardFromFEN("4kb2/8/8/8/8/8/8/2B1K3 w - - 0 1")));
    // c1 dark vs c8 light: mate is possible.
    CHECK(!ChessRulesEngine::isInsufficientMaterial(boardFromFEN("2b1k3/8/8/8/8/8/8/2B1K3 w - - 0 1")));
    CHECK(!ChessRulesEngine::isInsufficientMaterial(boardFromFEN("4k3/8/8/8/8/8/8/1NN1K3 w - - 0 1")));
    CHECK(!ChessRulesEngine::isInsufficientMaterial(boardFromFEN("4k3/8/8/8/8/8/P7/4K3 w - - 0 1")));
    CHECK(!ChessRulesEngine::isInsufficientMaterial(boardFromFEN("4k3/8/8/8/8/8/8/R3K3 w - - 0 1")));

    // Controller: capturing the last piece ends the game in a draw.
    ChessGameController g;
    CHECK(g.startFromFEN("4k3/8/8/8/8/8/3r4/4K3 w - - 0 1"));
    CHECK(play(g, "e1d2") == ChessGameController::MOVE_OK);
    CHECK(g.result() == RESULT_DRAW);
    CHECK(g.reason() == REASON_INSUFFICIENT_MATERIAL);
}

// ---------------------------------------------------------------------------
// Undo
// ---------------------------------------------------------------------------
static void testUndo()
{
    ChessGameController g;
    CHECK(!g.canUndo());
    CHECK(!g.undo());
    const std::string startFen = g.board().toFEN();
    CHECK(play(g, "e2e4") == ChessGameController::MOVE_OK);
    const std::string afterE4 = g.board().toFEN();
    CHECK(play(g, "d7d5") == ChessGameController::MOVE_OK);
    CHECK(play(g, "e4d5") == ChessGameController::MOVE_OK);
    CHECK_EQ(g.capturedBy(WHITE).size(), 1u);
    CHECK(g.undo());
    CHECK_EQ(g.capturedBy(WHITE).size(), 0u);
    CHECK(g.undo());
    CHECK_EQ(g.board().toFEN(), afterE4);
    CHECK(g.undo());
    CHECK_EQ(g.board().toFEN(), startFen);
    CHECK(!g.canUndo());
    CHECK(g.sanHistory().empty());
    CHECK(!g.hasLastMove());

    // Undo after checkmate resumes the game.
    const char* fools[] = { "f2f3", "e7e5", "g2g4", "d8h4" };
    CHECK(playAll(g, fools, 4));
    CHECK(g.isGameOver());
    CHECK(g.undo());
    CHECK(!g.isGameOver());
    CHECK(g.result() == RESULT_ONGOING);
    CHECK(g.reason() == REASON_NONE);
    CHECK(g.sideToMove() == BLACK);

    // Undo restores the clock snapshot.
    g.reset();
    g.setClock(60000, 2000);
    g.enableClock(true);
    g.tickClock(5000);
    CHECK_EQ(g.timeLeftMs(WHITE), 55000);
    CHECK(play(g, "e2e4") == ChessGameController::MOVE_OK);
    CHECK_EQ(g.timeLeftMs(WHITE), 57000);       // + increment
    g.tickClock(3000);
    CHECK_EQ(g.timeLeftMs(BLACK), 57000);
    CHECK(g.undo());
    CHECK_EQ(g.timeLeftMs(WHITE), 55000);
    CHECK_EQ(g.timeLeftMs(BLACK), 60000);
}

// ---------------------------------------------------------------------------
// Resign / agreement / timeout
// ---------------------------------------------------------------------------
static void testDecisions()
{
    ChessGameController g;
    g.resign(WHITE);
    CHECK(g.result() == RESULT_BLACK_WINS);
    CHECK(g.reason() == REASON_RESIGNATION);
    CHECK(play(g, "e2e4") == ChessGameController::MOVE_GAME_OVER);

    g.reset();
    CHECK(!g.isGameOver());
    g.resign(BLACK);
    CHECK(g.result() == RESULT_WHITE_WINS);

    g.reset();
    g.agreeDraw();
    CHECK(g.result() == RESULT_DRAW);
    CHECK(g.reason() == REASON_AGREEMENT);

    // Timeout through the clock.
    g.reset();
    g.setClock(1000, 0);
    g.enableClock(true);
    CHECK(g.clockEnabled());
    g.tickClock(400);
    CHECK(!g.isGameOver());
    g.tickClock(700);
    CHECK_EQ(g.timeLeftMs(WHITE), 0);
    CHECK(g.result() == RESULT_BLACK_WINS);
    CHECK(g.reason() == REASON_TIMEOUT);

    // Clock does not run when disabled.
    g.reset();
    g.enableClock(false);
    g.tickClock(5000);
    CHECK_EQ(g.timeLeftMs(WHITE), 1000);
    CHECK(!g.isGameOver());

    // Flag falls but the opponent has a lone king -> draw.
    g.enableClock(true);
    CHECK(g.startFromFEN("q3k3/8/8/8/8/8/8/4K3 b - - 0 1"));
    g.tickClock(2000);
    CHECK(g.result() == RESULT_DRAW);
    CHECK(g.reason() == REASON_INSUFFICIENT_MATERIAL);
    // Opponent has material -> loss.
    CHECK(g.startFromFEN("q3k3/8/8/8/8/8/8/4K3 w - - 0 1"));
    g.flagTimeout(WHITE);
    CHECK(g.result() == RESULT_BLACK_WINS);
    CHECK(g.reason() == REASON_TIMEOUT);
}

// ---------------------------------------------------------------------------
// SAN
// ---------------------------------------------------------------------------
static void testSAN()
{
    ChessBoard start;
    Move m;
    CHECK(ChessRulesEngine::findLegalMove(start, sq("e2"), sq("e4"), NONE, m));
    CHECK_EQ(ChessRulesEngine::toSAN(start, m), std::string("e4"));
    CHECK(ChessRulesEngine::findLegalMove(start, sq("g1"), sq("f3"), NONE, m));
    CHECK_EQ(ChessRulesEngine::toSAN(start, m), std::string("Nf3"));

    ChessGameController g;
    const char* moves[] = { "e2e4", "d7d5", "e4d5" };
    CHECK(playAll(g, moves, 3));
    CHECK_EQ(g.sanHistory()[2], std::string("exd5"));

    ChessBoard c = boardFromFEN("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
    CHECK(ChessRulesEngine::findLegalMove(c, sq("e1"), sq("g1"), NONE, m));
    CHECK_EQ(ChessRulesEngine::toSAN(c, m), std::string("O-O"));
    CHECK(ChessRulesEngine::findLegalMove(c, sq("e1"), sq("c1"), NONE, m));
    CHECK_EQ(ChessRulesEngine::toSAN(c, m), std::string("O-O-O"));

    ChessBoard p = boardFromFEN("8/4P3/8/7k/8/8/8/K7 w - - 0 1");
    CHECK(ChessRulesEngine::findLegalMove(p, sq("e7"), sq("e8"), QUEEN, m));
    CHECK_EQ(ChessRulesEngine::toSAN(p, m), std::string("e8=Q+"));

    // File disambiguation (knights b1 and f3 can both reach d2).
    ChessBoard n = boardFromFEN("4k3/8/8/8/8/5N2/8/1N2K3 w - - 0 1");
    CHECK(ChessRulesEngine::findLegalMove(n, sq("b1"), sq("d2"), NONE, m));
    CHECK_EQ(ChessRulesEngine::toSAN(n, m), std::string("Nbd2"));
    // Rank disambiguation (knights a1 and a3 can both reach c2).
    ChessBoard n2 = boardFromFEN("4k3/8/8/8/8/N7/8/N3K3 w - - 0 1");
    CHECK(ChessRulesEngine::findLegalMove(n2, sq("a1"), sq("c2"), NONE, m));
    CHECK_EQ(ChessRulesEngine::toSAN(n2, m), std::string("N1c2"));
    // King steps out of check.
    ChessBoard rc = boardFromFEN("4k3/8/8/8/8/8/8/R3K2r w - - 0 1");
    CHECK(ChessRulesEngine::findLegalMove(rc, sq("e1"), sq("f2"), NONE, m));
    CHECK_EQ(ChessRulesEngine::toSAN(rc, m), std::string("Kf2"));
}

// ---------------------------------------------------------------------------
// Save / load
// ---------------------------------------------------------------------------
static void testSaveLoad()
{
    ChessGameController g;
    g.setClock(300000, 3000);
    g.enableClock(true);
    const char* moves[] = { "e2e4", "d7d5", "e4d5", "g8f6", "g1f3", "f6d5", "f1c4", "c8g4", "e1g1" };
    CHECK(playAll(g, moves, 9));
    g.tickClock(1234);

    const std::string path = "build/chess_test_save.txt";
    CHECK(g.saveToFile(path));

    ChessGameController h;
    CHECK(h.loadFromFile(path));
    CHECK_EQ(h.board().toFEN(), g.board().toFEN());
    CHECK(h.sanHistory() == g.sanHistory());
    CHECK_EQ(h.moveHistory().size(), g.moveHistory().size());
    CHECK_EQ(h.timeLeftMs(WHITE), g.timeLeftMs(WHITE));
    CHECK_EQ(h.timeLeftMs(BLACK), g.timeLeftMs(BLACK));
    CHECK(h.clockEnabled());
    CHECK_EQ(h.capturedBy(WHITE).size(), g.capturedBy(WHITE).size());
    CHECK_EQ(h.capturedBy(BLACK).size(), g.capturedBy(BLACK).size());
    CHECK(h.canUndo());
    CHECK_EQ(h.sanHistory().back(), std::string("O-O"));

    // A finished game by resignation keeps its result.
    g.resign(BLACK);
    CHECK(g.saveToFile(path));
    CHECK(h.loadFromFile(path));
    CHECK(h.result() == RESULT_WHITE_WINS);
    CHECK(h.reason() == REASON_RESIGNATION);

    // Promotion moves survive the round trip, game from a custom FEN.
    ChessGameController pg;
    CHECK(pg.startFromFEN("8/P6k/8/8/8/8/6K1/8 w - - 0 1"));
    CHECK(play(pg, "a7a8n") == ChessGameController::MOVE_OK);
    CHECK(pg.saveToFile(path));
    ChessGameController ph;
    CHECK(ph.loadFromFile(path));
    CHECK_EQ(ph.board().toFEN(), pg.board().toFEN());
    CHECK_EQ(ph.startFEN(), pg.startFEN());

    // Missing / corrupt files are rejected and leave the game untouched.
    const std::string before = ph.board().toFEN();
    CHECK(!ph.loadFromFile("build/this_file_does_not_exist.txt"));
    CHECK_EQ(ph.board().toFEN(), before);
    std::remove(path.c_str());
}

static void testRepetitionKeyEnPassant()
{
    // After 1.e4 no black pawn can capture en passant, so the key must not
    // contain the e3 square even though FEN does.
    ChessGameController g;
    CHECK(play(g, "e2e4") == ChessGameController::MOVE_OK);
    CHECK_EQ(g.board().enPassantSquare(), sq("e3"));
    const std::string key = g.board().repetitionKey();
    CHECK(key.find("e3") == std::string::npos);
    // With a real en-passant capture available the square is included.
    ChessBoard b = boardFromFEN("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1");
    CHECK(b.repetitionKey().find("d6") != std::string::npos);
}

// ---------------------------------------------------------------------------
int main()
{
    std::printf("SIU Chess Arena - chess engine tests\n");
    std::printf("====================================\n");
    runTest("Square helpers", testSquareHelpers);
    runTest("Initial setup (32 pieces, 20 moves)", testInitialSetup);
    runTest("FEN round trip and validation", testFENRoundTrip);
    runTest("Perft: start position d1-4", testPerftStart);
    runTest("Perft: Kiwipete d1-3", testPerftKiwipete);
    runTest("Perft: position 3 d1-4", testPerftPosition3);
    runTest("Perft: position 4 d1-3", testPerftPosition4);
    runTest("Perft: position 5 d1-3", testPerftPosition5);
    runTest("Piece movement", testPieceMovement);
    runTest("Illegal move rejection", testIllegalMoves);
    runTest("Fool's mate -> checkmate", testFoolsMate);
    runTest("Stalemate", testStalemate);
    runTest("Castling rules", testCastling);
    runTest("En passant", testEnPassant);
    runTest("Promotion and underpromotion", testPromotion);
    runTest("Threefold repetition", testThreefold);
    runTest("Fifty-move rule", testFiftyMove);
    runTest("Insufficient material", testInsufficientMaterial);
    runTest("Undo", testUndo);
    runTest("Resign / agreement / timeout", testDecisions);
    runTest("SAN notation", testSAN);
    runTest("Repetition key en-passant rule", testRepetitionKeyEnPassant);
    runTest("Save / load round trip", testSaveLoad);

    std::printf("====================================\n");
    std::printf("%d passed, %d failed, %d total\n", g_testsPassed, g_testsFailed,
                g_testsPassed + g_testsFailed);
    return g_testsFailed == 0 ? 0 : 1;
}
