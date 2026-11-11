// ============================================================================
//  GameState.h - states of the game's finite-state machine (FSM).
//
//  MAIN_MENU -> CAMPUS -> INFORMATION_OFFICE -> REGISTRATION ->
//  INFORMATION_OFFICE (volunteer arrives) -> VOLUNTEER_GUIDE (corridor) ->
//  CHESS_ROOM -> CHESS_MATCH -> MATCH_RESULT -> CHESS_ROOM (judge announces)
//  -> AWARD_CEREMONY -> GAME_OVER
//  PAUSED is an overlay state that can be entered from any gameplay state.
// ============================================================================
#pragma once

enum GameState {
    MAIN_MENU = 0,
    INSTRUCTIONS,
    CAMPUS,
    INFORMATION_OFFICE,
    REGISTRATION,
    VOLUNTEER_GUIDE,
    CHESS_ROOM,
    CHESS_MATCH,
    MATCH_RESULT,
    AWARD_CEREMONY,
    PAUSED,
    GAME_OVER,
    STATE_COUNT
};

const char* stateName(GameState s);
