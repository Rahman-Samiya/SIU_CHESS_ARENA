// ============================================================================
//  RegistrationManager.h - validation rules for participant registration.
//
//  A name is valid when, after trimming spaces:
//    * it is 2-18 characters long,
//    * it contains only letters, spaces, dots, hyphens or apostrophes,
//    * it contains at least two letters,
//    * it does not repeat a space / punctuation twice in a row,
//  and the two players' names differ (case-insensitive).
// ============================================================================
#pragma once
#include <string>

struct TournamentData;

class RegistrationManager {
public:
    static std::string trim(const std::string& s);
    // Returns "" when valid, otherwise a human-readable error message.
    static std::string validateName(const std::string& raw);
    static std::string validatePair(const std::string& a, const std::string& b);
    // Normalizes capitalization: "arif hossain" -> "Arif Hossain".
    static std::string normalize(const std::string& raw);
    // Stores both names in the tournament data and assigns registration IDs.
    static void commit(TournamentData& data, const std::string& p1, const std::string& p2);
};
