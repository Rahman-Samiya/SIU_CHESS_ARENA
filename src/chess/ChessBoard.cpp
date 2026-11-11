// ============================================================================
//  ChessBoard.cpp  -  Position state, FEN import / export, repetition key.
// ============================================================================
#include "ChessBoard.h"
#include "ChessRulesEngine.h"

#include <sstream>
#include <vector>
#include <cstdlib>

namespace chess {

const char* const ChessBoard::START_FEN =
    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

ChessBoard::ChessBoard()
{
    setStartPosition();
}

void ChessBoard::clear()
{
    for (int i = 0; i < 64; ++i) squares_[i] = Piece();
    sideToMove_     = WHITE;
    castling_       = 0;
    epSquare_       = -1;
    halfmoveClock_  = 0;
    fullmoveNumber_ = 1;
}

void ChessBoard::setStartPosition()
{
    // Built directly (not via loadFEN) because loadFEN itself constructs a
    // temporary ChessBoard, which would otherwise recurse forever.
    clear();
    const PieceType backRank[8] = { ROOK, KNIGHT, BISHOP, QUEEN, KING, BISHOP, KNIGHT, ROOK };
    for (int f = 0; f < 8; ++f) {
        squares_[makeSquare(f, 0)] = Piece(backRank[f], WHITE);
        squares_[makeSquare(f, 1)] = Piece(PAWN, WHITE);
        squares_[makeSquare(f, 6)] = Piece(PAWN, BLACK);
        squares_[makeSquare(f, 7)] = Piece(backRank[f], BLACK);
    }
    castling_ = CASTLE_ALL;
}

// Small helper: parses a non-negative integer, returns false on bad text.
static bool parseNonNegativeInt(const std::string& s, int& out)
{
    if (s.empty() || s.size() > 6) return false;
    for (size_t i = 0; i < s.size(); ++i)
        if (s[i] < '0' || s[i] > '9') return false;
    out = std::atoi(s.c_str());
    return true;
}

// Parses Forsyth-Edwards Notation. The six fields are:
//   placement  side  castling  en-passant  halfmove-clock  fullmove-number
// The two clock fields are optional (defaults 0 and 1). The board is only
// modified if the whole string is valid.
bool ChessBoard::loadFEN(const std::string& fen)
{
    std::istringstream in(fen);
    std::string placement, side, castling = "-", ep = "-", half = "0", full = "1";
    if (!(in >> placement >> side)) return false;
    in >> castling >> ep >> half >> full;   // optional fields keep defaults

    ChessBoard b;
    b.clear();

    // 1) Piece placement: ranks 8 -> 1, separated by '/'.
    int rank = 7, file = 0;
    int kings[2] = { 0, 0 };
    for (size_t i = 0; i < placement.size(); ++i) {
        char c = placement[i];
        if (c == '/') {
            if (file != 8 || rank == 0) return false;
            --rank;
            file = 0;
        } else if (c >= '1' && c <= '8') {
            file += c - '0';
            if (file > 8) return false;
        } else {
            Piece p = charToPiece(c);
            if (p.empty() || file > 7) return false;
            // Pawns can never stand on the first or last rank.
            if (p.type == PAWN && (rank == 0 || rank == 7)) return false;
            if (p.type == KING) ++kings[p.color];
            b.squares_[makeSquare(file, rank)] = p;
            ++file;
        }
    }
    if (rank != 0 || file != 8) return false;
    if (kings[WHITE] != 1 || kings[BLACK] != 1) return false;

    // 2) Side to move.
    if (side == "w") b.sideToMove_ = WHITE;
    else if (side == "b") b.sideToMove_ = BLACK;
    else return false;

    // 3) Castling rights.
    if (castling != "-") {
        for (size_t i = 0; i < castling.size(); ++i) {
            switch (castling[i]) {
                case 'K': b.castling_ |= CASTLE_WHITE_KING;  break;
                case 'Q': b.castling_ |= CASTLE_WHITE_QUEEN; break;
                case 'k': b.castling_ |= CASTLE_BLACK_KING;  break;
                case 'q': b.castling_ |= CASTLE_BLACK_QUEEN; break;
                default: return false;
            }
        }
    }
    b.removeImpossibleCastlingRights();

    // 4) En-passant target square (must be on rank 6 if White is to move,
    //    rank 3 if Black is to move).
    if (ep != "-") {
        int sq = parseSquare(ep);
        if (sq < 0) return false;
        int expectedRank = (b.sideToMove_ == WHITE) ? 5 : 2;
        if (rankOf(sq) != expectedRank) return false;
        b.epSquare_ = sq;
    }

    // 5) and 6) clocks.
    if (!parseNonNegativeInt(half, b.halfmoveClock_)) return false;
    if (!parseNonNegativeInt(full, b.fullmoveNumber_)) return false;
    if (b.fullmoveNumber_ < 1) b.fullmoveNumber_ = 1;

    // The side NOT to move must not be in check (otherwise its king could be
    // captured, which is an impossible position).
    if (ChessRulesEngine::isInCheck(b, opposite(b.sideToMove_))) return false;

    *this = b;
    return true;
}

// Drops castling rights whose king or rook is not on its original square
// (keeps FEN input from producing impossible castling moves).
void ChessBoard::removeImpossibleCastlingRights()
{
    const Piece wk(KING, WHITE), bk(KING, BLACK), wr(ROOK, WHITE), br(ROOK, BLACK);
    if (squares_[4] != wk)  castling_ &= ~(CASTLE_WHITE_KING | CASTLE_WHITE_QUEEN);
    if (squares_[60] != bk) castling_ &= ~(CASTLE_BLACK_KING | CASTLE_BLACK_QUEEN);
    if (squares_[7] != wr)  castling_ &= ~CASTLE_WHITE_KING;
    if (squares_[0] != wr)  castling_ &= ~CASTLE_WHITE_QUEEN;
    if (squares_[63] != br) castling_ &= ~CASTLE_BLACK_KING;
    if (squares_[56] != br) castling_ &= ~CASTLE_BLACK_QUEEN;
}

std::string ChessBoard::placementFEN() const
{
    std::string s;
    for (int rank = 7; rank >= 0; --rank) {
        int emptyRun = 0;
        for (int file = 0; file < 8; ++file) {
            Piece p = squares_[makeSquare(file, rank)];
            if (p.empty()) {
                ++emptyRun;
            } else {
                if (emptyRun > 0) { s += static_cast<char>('0' + emptyRun); emptyRun = 0; }
                s += pieceToChar(p);
            }
        }
        if (emptyRun > 0) s += static_cast<char>('0' + emptyRun);
        if (rank > 0) s += '/';
    }
    return s;
}

std::string ChessBoard::castlingFEN() const
{
    std::string s;
    if (castling_ & CASTLE_WHITE_KING)  s += 'K';
    if (castling_ & CASTLE_WHITE_QUEEN) s += 'Q';
    if (castling_ & CASTLE_BLACK_KING)  s += 'k';
    if (castling_ & CASTLE_BLACK_QUEEN) s += 'q';
    if (s.empty()) s = "-";
    return s;
}

std::string ChessBoard::toFEN() const
{
    std::ostringstream out;
    out << placementFEN() << ' '
        << (sideToMove_ == WHITE ? 'w' : 'b') << ' '
        << castlingFEN() << ' '
        << squareName(epSquare_) << ' '
        << halfmoveClock_ << ' '
        << fullmoveNumber_;
    return out.str();
}

std::string ChessBoard::repetitionKey() const
{
    std::string key = placementFEN();
    key += (sideToMove_ == WHITE) ? " w " : " b ";
    key += castlingFEN();
    key += ' ';

    // The en-passant square only matters if a legal en-passant capture
    // really exists; otherwise two otherwise-identical positions would
    // wrongly be treated as different.
    int epForKey = -1;
    if (epSquare_ >= 0) {
        std::vector<Move> moves;
        ChessRulesEngine::generateLegalMoves(*this, moves);
        for (size_t i = 0; i < moves.size(); ++i) {
            if (moves[i].isEnPassant()) { epForKey = epSquare_; break; }
        }
    }
    key += squareName(epForKey);
    return key;
}

std::string ChessBoard::toAscii() const
{
    std::string s;
    for (int rank = 7; rank >= 0; --rank) {
        s += static_cast<char>('1' + rank);
        s += ' ';
        for (int file = 0; file < 8; ++file) {
            s += pieceToChar(squares_[makeSquare(file, rank)]);
            s += ' ';
        }
        s += '\n';
    }
    s += "  a b c d e f g h\n";
    return s;
}

} // namespace chess
