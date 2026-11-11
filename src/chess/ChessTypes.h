// ============================================================================
//  ChessTypes.h  -  Basic value types shared by the whole chess engine.
//
//  SIU Chess Arena - pure logic layer (no graphics, no OS headers).
//
//  Board coordinates:
//    A square is an integer 0..63 computed as  sq = rank * 8 + file
//      file 0..7  ->  'a'..'h'
//      rank 0..7  ->  '1'..'8'   (rank 0 is White's back rank)
//    so a1 = 0, h1 = 7, a8 = 56, h8 = 63.
// ============================================================================
#ifndef SIU_CHESS_TYPES_H
#define SIU_CHESS_TYPES_H

#include <string>

namespace chess {

// ---------------------------------------------------------------------------
// Colors and pieces
// ---------------------------------------------------------------------------
enum Color { WHITE = 0, BLACK = 1, NO_COLOR = 2 };

enum PieceType { NONE = 0, PAWN, KNIGHT, BISHOP, ROOK, QUEEN, KING };

// Returns the other player's color (WHITE <-> BLACK).
inline Color opposite(Color c)
{
    if (c == WHITE) return BLACK;
    if (c == BLACK) return WHITE;
    return NO_COLOR;
}

// A piece standing on a square. An empty square holds Piece() (type NONE).
struct Piece {
    PieceType type;
    Color     color;

    Piece() : type(NONE), color(NO_COLOR) {}
    Piece(PieceType t, Color c) : type(t), color(c) {}

    bool empty() const { return type == NONE; }
    bool operator==(const Piece& o) const { return type == o.type && color == o.color; }
    bool operator!=(const Piece& o) const { return !(*this == o); }
};

// FEN letter for a piece: uppercase = White, lowercase = Black, '.' = empty.
inline char pieceToChar(const Piece& p)
{
    static const char letters[] = ".PNBRQK";
    char c = letters[p.type];
    if (p.color == BLACK && c != '.') c = static_cast<char>(c - 'A' + 'a');
    return c;
}

// Inverse of pieceToChar. Returns an empty Piece for unknown characters.
inline Piece charToPiece(char ch)
{
    Color color = (ch >= 'a' && ch <= 'z') ? BLACK : WHITE;
    char up = (ch >= 'a' && ch <= 'z') ? static_cast<char>(ch - 'a' + 'A') : ch;
    switch (up) {
        case 'P': return Piece(PAWN, color);
        case 'N': return Piece(KNIGHT, color);
        case 'B': return Piece(BISHOP, color);
        case 'R': return Piece(ROOK, color);
        case 'Q': return Piece(QUEEN, color);
        case 'K': return Piece(KING, color);
        default:  return Piece();
    }
}

// ---------------------------------------------------------------------------
// Square helpers
// ---------------------------------------------------------------------------
inline int makeSquare(int file, int rank) { return rank * 8 + file; }
inline int fileOf(int sq) { return sq & 7; }
inline int rankOf(int sq) { return sq >> 3; }
inline bool isValidSquare(int sq) { return sq >= 0 && sq < 64; }
inline bool isOnBoard(int file, int rank) { return file >= 0 && file < 8 && rank >= 0 && rank < 8; }

// "e4" style name of a square ("-" for an invalid square such as -1).
inline std::string squareName(int sq)
{
    if (!isValidSquare(sq)) return "-";
    std::string s;
    s += static_cast<char>('a' + fileOf(sq));
    s += static_cast<char>('1' + rankOf(sq));
    return s;
}

// Parses "e4" -> square index. Returns -1 if the text is not a square.
inline int parseSquare(const std::string& s)
{
    if (s.size() != 2) return -1;
    int f = s[0] - 'a';
    int r = s[1] - '1';
    if (!isOnBoard(f, r)) return -1;
    return makeSquare(f, r);
}

// ---------------------------------------------------------------------------
// Moves
// ---------------------------------------------------------------------------
// Bit flags describing what kind of move it is (they can be combined, e.g.
// a capturing promotion has MF_CAPTURE | MF_PROMOTION).
enum MoveFlag {
    MF_NORMAL       = 0,
    MF_CAPTURE      = 1,
    MF_DOUBLE_PUSH  = 2,
    MF_EN_PASSANT   = 4,
    MF_CASTLE_KING  = 8,
    MF_CASTLE_QUEEN = 16,
    MF_PROMOTION    = 32
};

struct Move {
    int       from;       // origin square
    int       to;         // destination square
    PieceType promotion;  // piece a pawn becomes (NONE if not a promotion)
    int       flags;      // combination of MoveFlag bits
    Piece     moved;      // piece that moved (before promotion)
    Piece     captured;   // piece that was captured (empty if none)

    Move() : from(-1), to(-1), promotion(NONE), flags(MF_NORMAL) {}
    Move(int f, int t, int fl = MF_NORMAL, PieceType promo = NONE)
        : from(f), to(t), promotion(promo), flags(fl) {}

    bool isValid() const     { return from >= 0 && to >= 0; }
    bool isCapture() const   { return (flags & MF_CAPTURE) != 0; }
    bool isPromotion() const { return (flags & MF_PROMOTION) != 0; }
    bool isCastle() const    { return (flags & (MF_CASTLE_KING | MF_CASTLE_QUEEN)) != 0; }
    bool isEnPassant() const { return (flags & MF_EN_PASSANT) != 0; }

    // Coordinate ("UCI") notation, e.g. "e2e4" or "e7e8q".
    std::string toCoordinate() const
    {
        std::string s = squareName(from) + squareName(to);
        if (promotion != NONE) s += pieceToChar(Piece(promotion, BLACK));
        return s;
    }
};

// ---------------------------------------------------------------------------
// Game outcome
// ---------------------------------------------------------------------------
enum GameResult { RESULT_ONGOING, RESULT_WHITE_WINS, RESULT_BLACK_WINS, RESULT_DRAW };

enum ResultReason {
    REASON_NONE,
    REASON_CHECKMATE,
    REASON_RESIGNATION,
    REASON_TIMEOUT,
    REASON_STALEMATE,
    REASON_THREEFOLD,
    REASON_FIFTY_MOVE,
    REASON_INSUFFICIENT_MATERIAL,
    REASON_AGREEMENT
};

// Human readable text for a result reason (used by the UI).
inline const char* reasonToString(ResultReason r)
{
    switch (r) {
        case REASON_CHECKMATE:             return "Checkmate";
        case REASON_RESIGNATION:           return "Resignation";
        case REASON_TIMEOUT:               return "Time forfeit";
        case REASON_STALEMATE:             return "Stalemate";
        case REASON_THREEFOLD:             return "Threefold repetition";
        case REASON_FIFTY_MOVE:            return "Fifty-move rule";
        case REASON_INSUFFICIENT_MATERIAL: return "Insufficient material";
        case REASON_AGREEMENT:             return "Draw by agreement";
        case REASON_NONE:
        default:                           return "";
    }
}

} // namespace chess

#endif // SIU_CHESS_TYPES_H
