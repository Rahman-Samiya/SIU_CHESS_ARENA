#include "world/RegistrationManager.h"
#include "core/TournamentData.h"
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <cstdio>

std::string RegistrationManager::trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace((unsigned char)s[a])) ++a;
    while (b > a && std::isspace((unsigned char)s[b - 1])) --b;
    return s.substr(a, b - a);
}

static bool isNameChar(char c) {
    return std::isalpha((unsigned char)c) || c == ' ' || c == '.' || c == '-' || c == '\'';
}

std::string RegistrationManager::validateName(const std::string& raw) {
    std::string s = trim(raw);
    if (s.empty()) return "Name cannot be empty";
    if (s.size() < 2) return "Name is too short (min 2 letters)";
    if (s.size() > 18) return "Name is too long (max 18 characters)";
    int letters = 0;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (!isNameChar(c)) {
            if (std::isdigit((unsigned char)c)) return "Digits are not allowed in a name";
            return std::string("Invalid character '") + c + "'";
        }
        if (std::isalpha((unsigned char)c)) ++letters;
        else if (i > 0 && !std::isalpha((unsigned char)s[i - 1])) return "Remove repeated spaces or symbols";
    }
    if (letters < 2) return "Name must contain at least 2 letters";
    return "";
}

static std::string lower(const std::string& s) {
    std::string r = s;
    for (size_t i = 0; i < r.size(); ++i) r[i] = (char)std::tolower((unsigned char)r[i]);
    return r;
}

std::string RegistrationManager::validatePair(const std::string& a, const std::string& b) {
    if (lower(normalize(a)) == lower(normalize(b))) return "Both players cannot have the same name";
    return "";
}

std::string RegistrationManager::normalize(const std::string& raw) {
    std::string s = trim(raw);
    bool startWord = true;
    for (size_t i = 0; i < s.size(); ++i) {
        if (std::isalpha((unsigned char)s[i])) {
            s[i] = startWord ? (char)std::toupper((unsigned char)s[i]) : s[i];
            startWord = false;
        } else {
            startWord = (s[i] == ' ' || s[i] == '-');
        }
    }
    return s;
}

void RegistrationManager::commit(TournamentData& data, const std::string& p1, const std::string& p2) {
    data.names[0] = normalize(p1);
    data.names[1] = normalize(p2);
    int base = 10 + (int)(std::time(0) % 80);
    char buf[32];
    std::sprintf(buf, "SIU-CC-2026-%03d", base);
    data.ids[0] = buf;
    std::sprintf(buf, "SIU-CC-2026-%03d", base + 1);
    data.ids[1] = buf;
    data.registered = true;
}
