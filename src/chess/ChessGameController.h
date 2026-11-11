// ============================================================================
//  ChessGameController.h  -  One complete match, as seen by the UI.
//
//  The controller owns the current ChessBoard and everything around it:
//  move history (also in SAN), captured pieces, undo stack, repetition
//  history, the chess clock and the final result. The UI only talks to this
//  class; it never changes the board directly.
//
//  Draw rules applied automatically after every move:
//    stalemate, insufficient material, fifty-move rule and threefold
//    repetition. NOTE: in over-the-board FIDE chess the threefold and
//    fifty-move draws must be CLAIMED by a player; in this project they are
//    applied automatically as soon as they occur (a common simplification).
// ============================================================================
#ifndef SIU_CHESS_GAME_CONTROLLER_H
#define SIU_CHESS_GAME_CONTROLLER_H

#include <string>
#include <vector>
#include "ChessTypes.h"
#include "ChessBoard.h"

namespace chess {

class ChessGameController {
public:
    enum MoveStatus {
        MOVE_OK,                // move played
        MOVE_ILLEGAL,           // not a legal move (or wrong side's piece)
        MOVE_NEEDS_PROMOTION,   // legal pawn promotion, but no piece chosen yet
        MOVE_GAME_OVER          // the game has already finished
    };

    ChessGameController();

    // --- Game setup ---------------------------------------------------------
    void reset();                                    // new game from the start position
    bool startFromFEN(const std::string& fen);       // new game from any position

    // --- Position queries ---------------------------------------------------
    const ChessBoard& board() const { return board_; }
    Color sideToMove() const { return board_.sideToMove(); }
    bool  inCheck() const;
    void  legalMovesFrom(int sq, std::vector<Move>& out) const;
    bool  isPromotionMove(int from, int to) const;

    // --- Playing ------------------------------------------------------------
    MoveStatus tryMove(int from, int to, PieceType promotion = NONE);
    bool undo();                                     // takes back the last half-move
    bool canUndo() const { return !undoStack_.empty(); }

    // --- Ending the game by decision ---------------------------------------
    void resign(Color c);
    void agreeDraw();
    void flagTimeout(Color c);

    // --- Result -------------------------------------------------------------
    GameResult   result() const { return result_; }
    ResultReason reason() const { return reason_; }
    bool isGameOver() const { return result_ != RESULT_ONGOING; }

    // --- History ------------------------------------------------------------
    const std::vector<std::string>& sanHistory() const { return sanHistory_; }
    const std::vector<Move>&        moveHistory() const { return moveHistory_; }
    bool hasLastMove() const { return !moveHistory_.empty(); }
    Move lastMove() const;
    const std::vector<Piece>& capturedBy(Color c) const;   // pieces captured BY c
    const std::string& startFEN() const { return startFEN_; }

    // --- Chess clock (Fischer increment) -----------------------------------
    void setClock(int msPerSide, int incrementMs);   // also resets both clocks
    void enableClock(bool on) { clockEnabled_ = on; }
    bool clockEnabled() const { return clockEnabled_; }
    int  timeLeftMs(Color c) const;
    int  clockInitialMs() const { return clockInitialMs_; }
    int  clockIncrementMs() const { return clockIncrementMs_; }
    void tickClock(int dtMs);                        // runs the side-to-move's clock

    // --- Persistence --------------------------------------------------------
    bool saveToFile(const std::string& path) const;
    bool loadFromFile(const std::string& path);      // false (game unchanged) on error

private:
    // Everything needed to take back one half-move.
    struct UndoState {
        ChessBoard   board;
        GameResult   result;
        ResultReason reason;
        int          timeLeft[2];
        Piece        capturedPiece;   // piece taken by the move (may be empty)
        Color        capturer;
    };

    void startNewGame(const ChessBoard& start);
    void evaluateGameEnd();
    void setResult(GameResult r, ResultReason why);

    ChessBoard               board_;
    std::string              startFEN_;
    std::vector<Move>        moveHistory_;
    std::vector<std::string> sanHistory_;
    std::vector<std::string> positionKeys_;   // repetition keys, [0] = start position
    std::vector<UndoState>   undoStack_;
    std::vector<Piece>       captured_[2];

    GameResult   result_;
    ResultReason reason_;

    bool clockEnabled_;
    int  clockInitialMs_;
    int  clockIncrementMs_;
    int  timeLeft_[2];
};

} // namespace chess

#endif // SIU_CHESS_GAME_CONTROLLER_H
