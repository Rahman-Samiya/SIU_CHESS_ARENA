// ============================================================================
//  TournamentData.h - data shared between scenes for one tournament run:
//  registered player names, story progress flags and the final match result.
// ============================================================================
#pragma once
#include "chess/ChessTypes.h"
#include <string>

struct TournamentData {
    std::string names[2];        // [0] = Player 1 (White), [1] = Player 2 (Black)
    std::string ids[2];          // registration IDs, e.g. "SIU-CC-2026-017"
    bool registered;

    // Story progress flags (used by the FSM transition guards).
    bool volunteerMet;
    bool judgeBriefingDone;
    bool matchFinished;
    bool resultAnnounced;

    // Match outcome.
    chess::GameResult result;
    chess::ResultReason reason;
    int totalMoves;              // half-moves played
    int winnerIndex;             // 0, 1, or -1 for a draw

    TournamentData() { reset(); }

    void reset() {
        names[0] = names[1] = "";
        ids[0] = ids[1] = "";
        registered = false;
        volunteerMet = judgeBriefingDone = matchFinished = resultAnnounced = false;
        clearResult();
    }

    void clearResult() {
        result = chess::RESULT_ONGOING;
        reason = chess::REASON_NONE;
        totalMoves = 0;
        winnerIndex = -1;
        matchFinished = false;
        resultAnnounced = false;
    }

    bool isDraw() const { return result == chess::RESULT_DRAW; }
    std::string winnerName() const { return winnerIndex >= 0 ? names[winnerIndex] : std::string(); }
    std::string loserName() const { return winnerIndex >= 0 ? names[1 - winnerIndex] : std::string(); }
};
