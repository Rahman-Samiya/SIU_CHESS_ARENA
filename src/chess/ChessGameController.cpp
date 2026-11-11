// ============================================================================
//  ChessGameController.cpp  -  Match flow: moves, undo, results, clock, files.
// ============================================================================
#include "ChessGameController.h"
#include "ChessRulesEngine.h"

#include <fstream>
#include <sstream>
#include <algorithm>

namespace chess {

static const char* const SAVE_HEADER = "SIU_CHESS_ARENA_SAVE 1";

ChessGameController::ChessGameController()
    : result_(RESULT_ONGOING), reason_(REASON_NONE),
      clockEnabled_(false), clockInitialMs_(10 * 60 * 1000), clockIncrementMs_(0)
{
    timeLeft_[WHITE] = timeLeft_[BLACK] = clockInitialMs_;
    reset();
}

// ---------------------------------------------------------------------------
// Setup
// ---------------------------------------------------------------------------
void ChessGameController::reset()
{
    ChessBoard start;
    start.setStartPosition();
    startNewGame(start);
}

bool ChessGameController::startFromFEN(const std::string& fen)
{
    ChessBoard start;
    if (!start.loadFEN(fen)) return false;
    startNewGame(start);
    return true;
}

// Clears all history and starts a fresh game from 'start'. Clock settings
// (enabled / time control) are kept; both clocks are refilled.
void ChessGameController::startNewGame(const ChessBoard& start)
{
    board_ = start;
    startFEN_ = start.toFEN();
    moveHistory_.clear();
    sanHistory_.clear();
    undoStack_.clear();
    captured_[WHITE].clear();
    captured_[BLACK].clear();
    positionKeys_.clear();
    positionKeys_.push_back(board_.repetitionKey());
    result_ = RESULT_ONGOING;
    reason_ = REASON_NONE;
    timeLeft_[WHITE] = timeLeft_[BLACK] = clockInitialMs_;
    // A position loaded from FEN may already be finished (e.g. stalemate).
    evaluateGameEnd();
}

// ---------------------------------------------------------------------------
// Queries
// ---------------------------------------------------------------------------
bool ChessGameController::inCheck() const
{
    return ChessRulesEngine::isInCheck(board_, board_.sideToMove());
}

void ChessGameController::legalMovesFrom(int sq, std::vector<Move>& out) const
{
    out.clear();
    if (isGameOver()) return;           // no moves once the game has ended
    ChessRulesEngine::legalMovesFrom(board_, sq, out);
}

bool ChessGameController::isPromotionMove(int from, int to) const
{
    std::vector<Move> moves;
    legalMovesFrom(from, moves);
    for (size_t i = 0; i < moves.size(); ++i)
        if (moves[i].to == to && moves[i].isPromotion()) return true;
    return false;
}

Move ChessGameController::lastMove() const
{
    return moveHistory_.empty() ? Move() : moveHistory_.back();
}

const std::vector<Piece>& ChessGameController::capturedBy(Color c) const
{
    return captured_[c == BLACK ? BLACK : WHITE];
}

// ---------------------------------------------------------------------------
// Playing moves
// ---------------------------------------------------------------------------
ChessGameController::MoveStatus
ChessGameController::tryMove(int from, int to, PieceType promotion)
{
    if (isGameOver()) return MOVE_GAME_OVER;
    if (!isValidSquare(from) || !isValidSquare(to)) return MOVE_ILLEGAL;

    // Only the side to move may move (legalMovesFrom also enforces this).
    Piece p = board_.at(from);
    if (p.empty() || p.color != board_.sideToMove()) return MOVE_ILLEGAL;

    // Promotions need the player's choice of piece first.
    if (isPromotionMove(from, to) && promotion == NONE) return MOVE_NEEDS_PROMOTION;

    Move move;
    if (!ChessRulesEngine::findLegalMove(board_, from, to, promotion, move))
        return MOVE_ILLEGAL;   // includes an invalid promotion piece such as KING

    // Save the state for undo BEFORE changing anything.
    UndoState u;
    u.board         = board_;
    u.result        = result_;
    u.reason        = reason_;
    u.timeLeft[0]   = timeLeft_[0];
    u.timeLeft[1]   = timeLeft_[1];
    u.capturedPiece = move.captured;
    u.capturer      = board_.sideToMove();
    undoStack_.push_back(u);

    // SAN must be computed on the position BEFORE the move.
    sanHistory_.push_back(ChessRulesEngine::toSAN(board_, move));
    moveHistory_.push_back(move);
    if (!move.captured.empty()) captured_[u.capturer].push_back(move.captured);

    ChessRulesEngine::applyMove(board_, move);

    // Fischer increment for the player who just moved.
    if (clockEnabled_) timeLeft_[u.capturer] += clockIncrementMs_;

    positionKeys_.push_back(board_.repetitionKey());
    evaluateGameEnd();
    return MOVE_OK;
}

// Checks every automatic game-ending condition, most decisive first
// (checkmate beats any draw rule).
void ChessGameController::evaluateGameEnd()
{
    if (isGameOver()) return;
    const Color stm = board_.sideToMove();

    if (!ChessRulesEngine::hasAnyLegalMove(board_)) {
        if (ChessRulesEngine::isInCheck(board_, stm))
            setResult(stm == WHITE ? RESULT_BLACK_WINS : RESULT_WHITE_WINS, REASON_CHECKMATE);
        else
            setResult(RESULT_DRAW, REASON_STALEMATE);
        return;
    }
    if (ChessRulesEngine::isInsufficientMaterial(board_)) {
        setResult(RESULT_DRAW, REASON_INSUFFICIENT_MATERIAL);
        return;
    }
    // Threefold repetition: current position seen 3 times (auto-applied).
    const std::string& key = positionKeys_.back();
    if (std::count(positionKeys_.begin(), positionKeys_.end(), key) >= 3) {
        setResult(RESULT_DRAW, REASON_THREEFOLD);
        return;
    }
    // Fifty-move rule: 50 moves by each side = 100 half-moves (auto-applied).
    if (board_.halfmoveClock() >= 100) {
        setResult(RESULT_DRAW, REASON_FIFTY_MOVE);
        return;
    }
}

void ChessGameController::setResult(GameResult r, ResultReason why)
{
    result_ = r;
    reason_ = why;
}

bool ChessGameController::undo()
{
    if (undoStack_.empty()) return false;
    const UndoState& u = undoStack_.back();

    board_ = u.board;
    timeLeft_[0] = u.timeLeft[0];
    timeLeft_[1] = u.timeLeft[1];
    if (!u.capturedPiece.empty() && !captured_[u.capturer].empty())
        captured_[u.capturer].pop_back();

    // Moves can only be made while the game is ongoing, so the saved result
    // is "ongoing" - undoing also cancels a resignation / timeout / draw.
    result_ = u.result;
    reason_ = u.reason;

    moveHistory_.pop_back();
    sanHistory_.pop_back();
    positionKeys_.pop_back();
    undoStack_.pop_back();
    return true;
}

// ---------------------------------------------------------------------------
// Decisions
// ---------------------------------------------------------------------------
void ChessGameController::resign(Color c)
{
    if (isGameOver() || c == NO_COLOR) return;
    setResult(c == WHITE ? RESULT_BLACK_WINS : RESULT_WHITE_WINS, REASON_RESIGNATION);
}

void ChessGameController::agreeDraw()
{
    if (isGameOver()) return;
    setResult(RESULT_DRAW, REASON_AGREEMENT);
}

// FIDE 6.9: a player whose flag falls loses, UNLESS the opponent cannot
// possibly checkmate. Simplified here: if the opponent has only a king left
// the game is drawn, otherwise the flagged player loses.
void ChessGameController::flagTimeout(Color c)
{
    if (isGameOver() || c == NO_COLOR) return;
    const Color opp = opposite(c);
    bool oppHasOnlyKing = true;
    for (int sq = 0; sq < 64; ++sq) {
        Piece p = board_.at(sq);
        if (p.color == opp && p.type != KING) { oppHasOnlyKing = false; break; }
    }
    if (oppHasOnlyKing)
        setResult(RESULT_DRAW, REASON_INSUFFICIENT_MATERIAL);
    else
        setResult(c == WHITE ? RESULT_BLACK_WINS : RESULT_WHITE_WINS, REASON_TIMEOUT);
}

// ---------------------------------------------------------------------------
// Clock
// ---------------------------------------------------------------------------
void ChessGameController::setClock(int msPerSide, int incrementMs)
{
    clockInitialMs_   = std::max(0, msPerSide);
    clockIncrementMs_ = std::max(0, incrementMs);
    timeLeft_[WHITE] = timeLeft_[BLACK] = clockInitialMs_;
}

int ChessGameController::timeLeftMs(Color c) const
{
    return timeLeft_[c == BLACK ? BLACK : WHITE];
}

void ChessGameController::tickClock(int dtMs)
{
    if (!clockEnabled_ || isGameOver() || dtMs <= 0) return;
    const Color stm = board_.sideToMove();
    timeLeft_[stm] -= dtMs;
    if (timeLeft_[stm] <= 0) {
        timeLeft_[stm] = 0;
        flagTimeout(stm);
    }
}

// ---------------------------------------------------------------------------
// Save / load
//
// File format (plain text, one item per line):
//   SIU_CHESS_ARENA_SAVE 1
//   FEN <starting position FEN>
//   CLOCK <enabled 0|1> <initialMs> <incrementMs> <whiteMs> <blackMs>
//   RESULT <result code> <reason code>
//   MOVES <count>
//   e2e4 e7e5 g1f3 ...            (coordinate notation, promotion as e7e8q)
//   END
// ---------------------------------------------------------------------------
bool ChessGameController::saveToFile(const std::string& path) const
{
    std::ofstream out(path.c_str());
    if (!out) return false;
    out << SAVE_HEADER << '\n';
    out << "FEN " << startFEN_ << '\n';
    out << "CLOCK " << (clockEnabled_ ? 1 : 0) << ' ' << clockInitialMs_ << ' '
        << clockIncrementMs_ << ' ' << timeLeft_[WHITE] << ' ' << timeLeft_[BLACK] << '\n';
    out << "RESULT " << static_cast<int>(result_) << ' ' << static_cast<int>(reason_) << '\n';
    out << "MOVES " << moveHistory_.size() << '\n';
    for (size_t i = 0; i < moveHistory_.size(); ++i) {
        out << moveHistory_[i].toCoordinate();
        out << ((i + 1) % 16 == 0 || i + 1 == moveHistory_.size() ? '\n' : ' ');
    }
    out << "END\n";
    return static_cast<bool>(out);
}

// Converts "e7e8q" into from / to / promotion. Returns false if malformed.
static bool parseCoordinateMove(const std::string& s, int& from, int& to, PieceType& promo)
{
    if (s.size() != 4 && s.size() != 5) return false;
    from = parseSquare(s.substr(0, 2));
    to   = parseSquare(s.substr(2, 2));
    promo = NONE;
    if (from < 0 || to < 0) return false;
    if (s.size() == 5) {
        Piece p = charToPiece(s[4]);
        if (p.type != QUEEN && p.type != ROOK && p.type != BISHOP && p.type != KNIGHT)
            return false;
        promo = p.type;
    }
    return true;
}

bool ChessGameController::loadFromFile(const std::string& path)
{
    std::ifstream in(path.c_str());
    if (!in) return false;

    std::string line;
    if (!std::getline(in, line)) return false;
    if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
    if (line != SAVE_HEADER) return false;

    std::string fen;
    int enabled = 0, initMs = 0, incMs = 0, whiteMs = 0, blackMs = 0;
    int resultCode = 0, reasonCode = 0;
    size_t moveCount = 0;
    bool haveFen = false, haveMoves = false;
    std::vector<std::string> moveTexts;

    // Read the keyed header lines until MOVES, then read the move tokens.
    std::string key;
    while (in >> key) {
        if (key == "FEN") {
            std::getline(in, fen);
            size_t start = fen.find_first_not_of(" \t");
            fen = (start == std::string::npos) ? "" : fen.substr(start);
            if (!fen.empty() && fen[fen.size() - 1] == '\r') fen.erase(fen.size() - 1);
            haveFen = true;
        } else if (key == "CLOCK") {
            if (!(in >> enabled >> initMs >> incMs >> whiteMs >> blackMs)) return false;
        } else if (key == "RESULT") {
            if (!(in >> resultCode >> reasonCode)) return false;
        } else if (key == "MOVES") {
            if (!(in >> moveCount)) return false;
            for (size_t i = 0; i < moveCount; ++i) {
                std::string mv;
                if (!(in >> mv)) return false;
                moveTexts.push_back(mv);
            }
            haveMoves = true;
        } else if (key == "END") {
            break;
        } else {
            return false;   // unknown section
        }
    }
    if (!haveFen || !haveMoves) return false;

    // Rebuild the game in a temporary controller so that a corrupt file
    // leaves the current game untouched. Replaying through tryMove rebuilds
    // SAN, captures, undo stack and the repetition history.
    ChessGameController g;
    g.setClock(initMs, incMs);
    g.enableClock(false);                 // no increments while replaying
    if (!g.startFromFEN(fen)) return false;
    for (size_t i = 0; i < moveTexts.size(); ++i) {
        int from, to;
        PieceType promo;
        if (!parseCoordinateMove(moveTexts[i], from, to, promo)) return false;
        if (g.tryMove(from, to, promo) != MOVE_OK) return false;
    }

    g.enableClock(enabled != 0);
    g.timeLeft_[WHITE] = std::max(0, whiteMs);
    g.timeLeft_[BLACK] = std::max(0, blackMs);

    // Results that cannot be reproduced by replaying moves (resignation,
    // time forfeit, agreed draw) are restored from the file.
    if (!g.isGameOver() && resultCode >= RESULT_WHITE_WINS && resultCode <= RESULT_DRAW &&
        reasonCode >= REASON_CHECKMATE && reasonCode <= REASON_AGREEMENT) {
        g.setResult(static_cast<GameResult>(resultCode), static_cast<ResultReason>(reasonCode));
    }

    *this = g;
    return true;
}

} // namespace chess
