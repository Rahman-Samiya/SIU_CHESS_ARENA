// ============================================================================
//  ChessRulesEngine.cpp  -  Move generation, legality, attacks, SAN, perft.
// ============================================================================
#include "ChessRulesEngine.h"

namespace chess {

// ---------------------------------------------------------------------------
// Direction tables as (file delta, rank delta) pairs. Working with file/rank
// deltas instead of raw index offsets makes it impossible for a move to
// "wrap around" from the h-file to the a-file.
// ---------------------------------------------------------------------------
static const int KNIGHT_DELTAS[8][2] = {
    { 1, 2 }, { 2, 1 }, { 2, -1 }, { 1, -2 },
    { -1, -2 }, { -2, -1 }, { -2, 1 }, { -1, 2 }
};
static const int KING_DELTAS[8][2] = {
    { 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 1 },
    { -1, 0 }, { -1, -1 }, { 0, -1 }, { 1, -1 }
};
static const int BISHOP_DIRS[4][2] = { { 1, 1 }, { 1, -1 }, { -1, 1 }, { -1, -1 } };
static const int ROOK_DIRS[4][2]   = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };

// Pawns move "up" the board for White (+1 rank) and "down" for Black.
static int pawnDirection(Color c) { return c == WHITE ? 1 : -1; }

// Which castling rights survive when a piece moves FROM or TO this square.
// Moving the king loses both rights; moving a rook - or having it captured
// on its home square - loses the right on that side.
static int castlingMaskFor(int sq)
{
    switch (sq) {
        case 0:  return ~ChessBoard::CASTLE_WHITE_QUEEN;   // a1 rook
        case 4:  return ~(ChessBoard::CASTLE_WHITE_KING | ChessBoard::CASTLE_WHITE_QUEEN); // e1
        case 7:  return ~ChessBoard::CASTLE_WHITE_KING;    // h1 rook
        case 56: return ~ChessBoard::CASTLE_BLACK_QUEEN;   // a8 rook
        case 60: return ~(ChessBoard::CASTLE_BLACK_KING | ChessBoard::CASTLE_BLACK_QUEEN); // e8
        case 63: return ~ChessBoard::CASTLE_BLACK_KING;    // h8 rook
        default: return ChessBoard::CASTLE_ALL;
    }
}

// ===========================================================================
// Attack detection
// ===========================================================================

// Looks outward from 'sq' as if it were each kind of piece. If, for example,
// a knight jump from sq lands on an enemy knight, that knight attacks sq.
bool ChessRulesEngine::isSquareAttacked(const ChessBoard& b, int sq, Color byColor)
{
    const int f = fileOf(sq), r = rankOf(sq);

    // Pawns: an attacking pawn stands one rank "behind" sq (from its own
    // point of view) on an adjacent file.
    const int pr = r - pawnDirection(byColor);
    for (int df = -1; df <= 1; df += 2) {
        if (isOnBoard(f + df, pr)) {
            Piece p = b.at(makeSquare(f + df, pr));
            if (p.type == PAWN && p.color == byColor) return true;
        }
    }

    // Knights and the king (single steps).
    for (int i = 0; i < 8; ++i) {
        int nf = f + KNIGHT_DELTAS[i][0], nr = r + KNIGHT_DELTAS[i][1];
        if (isOnBoard(nf, nr)) {
            Piece p = b.at(makeSquare(nf, nr));
            if (p.type == KNIGHT && p.color == byColor) return true;
        }
        nf = f + KING_DELTAS[i][0];
        nr = r + KING_DELTAS[i][1];
        if (isOnBoard(nf, nr)) {
            Piece p = b.at(makeSquare(nf, nr));
            if (p.type == KING && p.color == byColor) return true;
        }
    }

    // Sliding pieces: walk each ray until the first piece is met.
    for (int i = 0; i < 4; ++i) {
        // Diagonals: bishop or queen.
        int nf = f + BISHOP_DIRS[i][0], nr = r + BISHOP_DIRS[i][1];
        while (isOnBoard(nf, nr)) {
            Piece p = b.at(makeSquare(nf, nr));
            if (!p.empty()) {
                if (p.color == byColor && (p.type == BISHOP || p.type == QUEEN)) return true;
                break;
            }
            nf += BISHOP_DIRS[i][0];
            nr += BISHOP_DIRS[i][1];
        }
        // Straight lines: rook or queen.
        nf = f + ROOK_DIRS[i][0];
        nr = r + ROOK_DIRS[i][1];
        while (isOnBoard(nf, nr)) {
            Piece p = b.at(makeSquare(nf, nr));
            if (!p.empty()) {
                if (p.color == byColor && (p.type == ROOK || p.type == QUEEN)) return true;
                break;
            }
            nf += ROOK_DIRS[i][0];
            nr += ROOK_DIRS[i][1];
        }
    }
    return false;
}

int ChessRulesEngine::findKing(const ChessBoard& b, Color c)
{
    for (int sq = 0; sq < 64; ++sq) {
        Piece p = b.at(sq);
        if (p.type == KING && p.color == c) return sq;
    }
    return -1;
}

bool ChessRulesEngine::isInCheck(const ChessBoard& b, Color c)
{
    int k = findKing(b, c);
    return k >= 0 && isSquareAttacked(b, k, opposite(c));
}

// ===========================================================================
// Pseudo-legal move generation
// ===========================================================================

// Creates a Move, fills in the moved / captured pieces and appends it.
void ChessRulesEngine::addMove(const ChessBoard& b, int from, int to, int flags,
                               PieceType promo, std::vector<Move>& out)
{
    Move m(from, to, flags, promo);
    m.moved = b.at(from);
    if (flags & MF_EN_PASSANT)
        m.captured = b.at(makeSquare(fileOf(to), rankOf(from)));  // pawn beside us
    else
        m.captured = b.at(to);
    out.push_back(m);
}

void ChessRulesEngine::addPawnMoves(const ChessBoard& b, int sq, std::vector<Move>& out)
{
    static const PieceType PROMOS[4] = { QUEEN, ROOK, BISHOP, KNIGHT };

    const Color us   = b.at(sq).color;
    const int dir    = pawnDirection(us);
    const int f      = fileOf(sq), r = rankOf(sq);
    const int startR = (us == WHITE) ? 1 : 6;
    const int promoR = (us == WHITE) ? 7 : 0;
    const int nr     = r + dir;
    if (nr < 0 || nr > 7) return;   // cannot happen in legal positions

    // Forward pushes (never captures).
    int one = makeSquare(f, nr);
    if (b.at(one).empty()) {
        if (nr == promoR) {
            for (int i = 0; i < 4; ++i) addMove(b, sq, one, MF_PROMOTION, PROMOS[i], out);
        } else {
            addMove(b, sq, one, MF_NORMAL, NONE, out);
            if (r == startR) {
                int two = makeSquare(f, r + 2 * dir);
                if (b.at(two).empty()) addMove(b, sq, two, MF_DOUBLE_PUSH, NONE, out);
            }
        }
    }

    // Diagonal captures, including en passant.
    for (int df = -1; df <= 1; df += 2) {
        int nf = f + df;
        if (nf < 0 || nf > 7) continue;
        int to = makeSquare(nf, nr);
        Piece target = b.at(to);
        if (!target.empty() && target.color != us) {
            if (nr == promoR) {
                for (int i = 0; i < 4; ++i)
                    addMove(b, sq, to, MF_CAPTURE | MF_PROMOTION, PROMOS[i], out);
            } else {
                addMove(b, sq, to, MF_CAPTURE, NONE, out);
            }
        } else if (to == b.enPassantSquare() && target.empty()) {
            // The pawn being captured sits beside us, on our current rank.
            Piece victim = b.at(makeSquare(nf, r));
            if (victim.type == PAWN && victim.color != us)
                addMove(b, sq, to, MF_CAPTURE | MF_EN_PASSANT, NONE, out);
        }
    }
}

// Knight and king: a fixed list of single jumps/steps.
void ChessRulesEngine::addStepMoves(const ChessBoard& b, int sq, const int (*deltas)[2],
                                    int count, std::vector<Move>& out)
{
    const Color us = b.at(sq).color;
    const int f = fileOf(sq), r = rankOf(sq);
    for (int i = 0; i < count; ++i) {
        int nf = f + deltas[i][0], nr = r + deltas[i][1];
        if (!isOnBoard(nf, nr)) continue;
        int to = makeSquare(nf, nr);
        Piece target = b.at(to);
        if (target.empty())            addMove(b, sq, to, MF_NORMAL, NONE, out);
        else if (target.color != us)   addMove(b, sq, to, MF_CAPTURE, NONE, out);
    }
}

// Bishop, rook, queen: slide along each direction until blocked.
void ChessRulesEngine::addSlideMoves(const ChessBoard& b, int sq, const int (*dirs)[2],
                                     int count, std::vector<Move>& out)
{
    const Color us = b.at(sq).color;
    for (int i = 0; i < count; ++i) {
        int nf = fileOf(sq) + dirs[i][0], nr = rankOf(sq) + dirs[i][1];
        while (isOnBoard(nf, nr)) {
            int to = makeSquare(nf, nr);
            Piece target = b.at(to);
            if (target.empty()) {
                addMove(b, sq, to, MF_NORMAL, NONE, out);
            } else {
                if (target.color != us) addMove(b, sq, to, MF_CAPTURE, NONE, out);
                break;   // blocked
            }
            nf += dirs[i][0];
            nr += dirs[i][1];
        }
    }
}

// Castling: the king must still have the right, the squares between king
// and rook must be empty, and the king may not be in check, pass through an
// attacked square, or land on one.
void ChessRulesEngine::addCastlingMoves(const ChessBoard& b, int sq, std::vector<Move>& out)
{
    const Color us   = b.at(sq).color;
    const Color them = opposite(us);
    const int home   = (us == WHITE) ? 4 : 60;          // e1 / e8
    if (sq != home) return;
    const int kRight = (us == WHITE) ? ChessBoard::CASTLE_WHITE_KING  : ChessBoard::CASTLE_BLACK_KING;
    const int qRight = (us == WHITE) ? ChessBoard::CASTLE_WHITE_QUEEN : ChessBoard::CASTLE_BLACK_QUEEN;
    const Piece rook(ROOK, us);

    if (!b.hasCastlingRight(kRight) && !b.hasCastlingRight(qRight)) return;
    if (isSquareAttacked(b, home, them)) return;          // cannot castle out of check

    // King side: f and g files empty; f and g not attacked.
    if (b.hasCastlingRight(kRight) && b.at(home + 3) == rook &&
        b.at(home + 1).empty() && b.at(home + 2).empty() &&
        !isSquareAttacked(b, home + 1, them) && !isSquareAttacked(b, home + 2, them)) {
        addMove(b, home, home + 2, MF_CASTLE_KING, NONE, out);
    }
    // Queen side: b, c, d files empty; only d and c must be safe (the rook,
    // not the king, crosses the b-file).
    if (b.hasCastlingRight(qRight) && b.at(home - 4) == rook &&
        b.at(home - 1).empty() && b.at(home - 2).empty() && b.at(home - 3).empty() &&
        !isSquareAttacked(b, home - 1, them) && !isSquareAttacked(b, home - 2, them)) {
        addMove(b, home, home - 2, MF_CASTLE_QUEEN, NONE, out);
    }
}

// Generates pseudo-legal moves for the side to move. If onlyFrom >= 0 only
// the piece on that square is considered.
void ChessRulesEngine::generatePseudoMoves(const ChessBoard& b, std::vector<Move>& out,
                                           int onlyFrom)
{
    const Color us = b.sideToMove();
    int first = 0, last = 63;
    if (onlyFrom >= 0) first = last = onlyFrom;

    for (int sq = first; sq <= last; ++sq) {
        Piece p = b.at(sq);
        if (p.empty() || p.color != us) continue;
        switch (p.type) {
            case PAWN:   addPawnMoves(b, sq, out); break;
            case KNIGHT: addStepMoves(b, sq, KNIGHT_DELTAS, 8, out); break;
            case BISHOP: addSlideMoves(b, sq, BISHOP_DIRS, 4, out); break;
            case ROOK:   addSlideMoves(b, sq, ROOK_DIRS, 4, out); break;
            case QUEEN:
                addSlideMoves(b, sq, BISHOP_DIRS, 4, out);
                addSlideMoves(b, sq, ROOK_DIRS, 4, out);
                break;
            case KING:
                addStepMoves(b, sq, KING_DELTAS, 8, out);
                addCastlingMoves(b, sq, out);
                break;
            default: break;
        }
    }
}

// ===========================================================================
// Legal move generation
// ===========================================================================

// Plays the move on a scratch copy and checks the mover's king is safe.
bool ChessRulesEngine::leavesKingSafe(const ChessBoard& b, const Move& m)
{
    ChessBoard copy = b;
    applyMove(copy, m);
    return !isInCheck(copy, b.sideToMove());
}

void ChessRulesEngine::generateLegalMoves(const ChessBoard& b, std::vector<Move>& out)
{
    out.clear();
    std::vector<Move> pseudo;
    pseudo.reserve(64);
    generatePseudoMoves(b, pseudo, -1);
    for (size_t i = 0; i < pseudo.size(); ++i)
        if (leavesKingSafe(b, pseudo[i])) out.push_back(pseudo[i]);
}

void ChessRulesEngine::legalMovesFrom(const ChessBoard& b, int sq, std::vector<Move>& out)
{
    out.clear();
    if (!isValidSquare(sq)) return;
    std::vector<Move> pseudo;
    generatePseudoMoves(b, pseudo, sq);
    for (size_t i = 0; i < pseudo.size(); ++i)
        if (leavesKingSafe(b, pseudo[i])) out.push_back(pseudo[i]);
}

bool ChessRulesEngine::hasAnyLegalMove(const ChessBoard& b)
{
    std::vector<Move> pseudo;
    generatePseudoMoves(b, pseudo, -1);
    for (size_t i = 0; i < pseudo.size(); ++i)
        if (leavesKingSafe(b, pseudo[i])) return true;
    return false;
}

bool ChessRulesEngine::findLegalMove(const ChessBoard& b, int from, int to,
                                     PieceType promotion, Move& out)
{
    std::vector<Move> moves;
    legalMovesFrom(b, from, moves);
    for (size_t i = 0; i < moves.size(); ++i) {
        if (moves[i].to != to) continue;
        if (moves[i].isPromotion() && moves[i].promotion != promotion) continue;
        out = moves[i];
        return true;
    }
    return false;
}

// ===========================================================================
// Making a move
// ===========================================================================
void ChessRulesEngine::applyMove(ChessBoard& b, const Move& m)
{
    const Piece mover  = b.at(m.from);
    const Color us     = mover.color;
    const bool capture = !b.at(m.to).empty() || (m.flags & MF_EN_PASSANT);

    // En passant: the captured pawn is NOT on the destination square.
    if (m.flags & MF_EN_PASSANT)
        b.clearSquare(makeSquare(fileOf(m.to), rankOf(m.from)));

    // Move the piece (promoting it if needed).
    Piece placed = mover;
    if (m.promotion != NONE) placed.type = m.promotion;
    b.setPiece(m.to, placed);
    b.clearSquare(m.from);

    // Castling also moves the rook.
    if (m.flags & MF_CASTLE_KING) {          // rook h -> f
        b.setPiece(m.to - 1, b.at(m.to + 1));
        b.clearSquare(m.to + 1);
    } else if (m.flags & MF_CASTLE_QUEEN) {  // rook a -> d
        b.setPiece(m.to + 1, b.at(m.to - 2));
        b.clearSquare(m.to - 2);
    }

    // Castling rights (covers king moves, rook moves and rook captures).
    b.setCastlingRights(b.castlingRights() & castlingMaskFor(m.from) & castlingMaskFor(m.to));

    // En-passant target: the square the pawn skipped over.
    b.setEnPassantSquare((m.flags & MF_DOUBLE_PUSH) ? (m.from + m.to) / 2 : -1);

    // Fifty-move counter resets on any pawn move or capture.
    if (mover.type == PAWN || capture) b.setHalfmoveClock(0);
    else b.setHalfmoveClock(b.halfmoveClock() + 1);

    // Full-move number increases after Black's move.
    if (us == BLACK) b.setFullmoveNumber(b.fullmoveNumber() + 1);

    b.setSideToMove(opposite(us));
}

// ===========================================================================
// Game-end helpers
// ===========================================================================
bool ChessRulesEngine::isCheckmate(const ChessBoard& b)
{
    return isInCheck(b, b.sideToMove()) && !hasAnyLegalMove(b);
}

bool ChessRulesEngine::isStalemate(const ChessBoard& b)
{
    return !isInCheck(b, b.sideToMove()) && !hasAnyLegalMove(b);
}

bool ChessRulesEngine::isInsufficientMaterial(const ChessBoard& b)
{
    int knights = 0, lightBishops = 0, darkBishops = 0;
    for (int sq = 0; sq < 64; ++sq) {
        Piece p = b.at(sq);
        switch (p.type) {
            case PAWN: case ROOK: case QUEEN:
                return false;                 // mate is always still possible
            case KNIGHT:
                ++knights;
                break;
            case BISHOP:
                // a1 (file 0 + rank 0 = even) is a dark square.
                if ((fileOf(sq) + rankOf(sq)) % 2 == 0) ++darkBishops;
                else ++lightBishops;
                break;
            default:
                break;
        }
    }
    const int minors = knights + lightBishops + darkBishops;
    if (minors <= 1) return true;                        // K v K, K+B v K, K+N v K
    if (knights == 0 && (lightBishops == 0 || darkBishops == 0))
        return true;                                     // all bishops on one colour
    return false;                                        // e.g. K+N+N v K is not automatic
}

// ===========================================================================
// Perft and notation
// ===========================================================================

// Perft = "performance test": counts all move sequences of a given length.
// Comparing with well-known reference numbers validates the move generator.
unsigned long long ChessRulesEngine::perft(const ChessBoard& b, int depth)
{
    if (depth <= 0) return 1ULL;
    std::vector<Move> moves;
    generateLegalMoves(b, moves);
    if (depth == 1) return static_cast<unsigned long long>(moves.size());

    unsigned long long nodes = 0;
    for (size_t i = 0; i < moves.size(); ++i) {
        ChessBoard next = b;
        applyMove(next, moves[i]);
        nodes += perft(next, depth - 1);
    }
    return nodes;
}

// Standard Algebraic Notation, e.g. "e4", "Nbd2", "exd5", "e8=Q+", "O-O-O#".
std::string ChessRulesEngine::toSAN(const ChessBoard& before, const Move& m)
{
    static const char LETTERS[] = " PNBRQK";
    std::string san;
    const Piece p = before.at(m.from);

    if (m.flags & MF_CASTLE_KING) {
        san = "O-O";
    } else if (m.flags & MF_CASTLE_QUEEN) {
        san = "O-O-O";
    } else {
        const bool capture = !before.at(m.to).empty() || (m.flags & MF_EN_PASSANT);
        if (p.type == PAWN) {
            if (capture) san += static_cast<char>('a' + fileOf(m.from));
        } else {
            san += LETTERS[p.type];

            // Disambiguation: another identical piece can reach the same square.
            std::vector<Move> all;
            generateLegalMoves(before, all);
            bool ambiguous = false, sameFile = false, sameRank = false;
            for (size_t i = 0; i < all.size(); ++i) {
                const Move& o = all[i];
                if (o.to != m.to || o.from == m.from) continue;
                if (before.at(o.from) != p) continue;
                ambiguous = true;
                if (fileOf(o.from) == fileOf(m.from)) sameFile = true;
                if (rankOf(o.from) == rankOf(m.from)) sameRank = true;
            }
            if (ambiguous) {
                if (!sameFile)      san += static_cast<char>('a' + fileOf(m.from));
                else if (!sameRank) san += static_cast<char>('1' + rankOf(m.from));
                else                san += squareName(m.from);
            }
        }
        if (capture) san += 'x';
        san += squareName(m.to);
        if (m.promotion != NONE) {
            san += '=';
            san += LETTERS[m.promotion];
        }
    }

    // Check / checkmate suffix.
    ChessBoard after = before;
    applyMove(after, m);
    if (isInCheck(after, after.sideToMove()))
        san += hasAnyLegalMove(after) ? '+' : '#';
    return san;
}

} // namespace chess
