#include "validation.h"
#include "utils.h"
#include <cctype>
#include <algorithm>

bool Validation::isValidName(const std::string& name) {
    std::string trimmed = Utils::trim(name);
    if (trimmed.empty()) return false;
    // Letters, spaces, and a couple of common name punctuation marks only.
    for (char c : trimmed) {
        if (!std::isalpha(static_cast<unsigned char>(c)) && c != ' ' && c != '.' && c != '\'' && c != '-') {
            return false;
        }
    }
    return true;
}

bool Validation::isValidPhone(const std::string& phone) {
    std::string trimmed = Utils::trim(phone);
    if (trimmed.size() < 7) return false;
    int digitCount = 0;
    for (char c : trimmed) {
        if (std::isdigit(static_cast<unsigned char>(c))) digitCount++;
        else if (c != '-' && c != '+' && c != ' ') return false;
    }
    return digitCount >= 7;
}

bool Validation::isValidPin(const std::string& pin) {
    if (static_cast<int>(pin.size()) != PIN_LENGTH) return false;
    for (char c : pin) {
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    }
    return true;
}

bool Validation::isValidAmountString(const std::string& s, double& outAmount) {
    std::string trimmed = Utils::trim(s);
    // 15 digits is far beyond any realistic bank amount; rejecting longer
    // input here keeps std::stod below from ever overflowing.
    if (trimmed.empty() || trimmed.size() > 15) return false;

    int digitCount = 0;
    int dotCount = 0;
    for (char c : trimmed) {
        if (c == '.') {
            dotCount++;
            if (dotCount > 1) return false;
        } else if (!std::isdigit(static_cast<unsigned char>(c))) {
            return false;
        } else {
            digitCount++;
        }
    }
    if (digitCount == 0) return false;

    outAmount = std::stod(trimmed); // safe: format already verified above
    return outAmount > 0.0;
}

bool Validation::isValidAccountType(const std::string& s) {
    std::string lower = s;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                    [](unsigned char c) { return std::tolower(c); });
    return lower == "savings" || lower == "current";
}

bool Validation::isValidAccountNumberString(const std::string& s) {
    if (s.empty() || s.size() > 9) return false;
    for (char c : s) {
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    }
    return true;
}

bool Validation::isValidDateString(const std::string& s) {
    if (s.size() != 10) return false;
    for (size_t i = 0; i < s.size(); i++) {
        if (i == 4 || i == 7) {
            if (s[i] != '-') return false;
        } else if (!std::isdigit(static_cast<unsigned char>(s[i]))) {
            return false;
        }
    }
    int month = std::stoi(s.substr(5, 2));
    int day = std::stoi(s.substr(8, 2));
    return month >= 1 && month <= 12 && day >= 1 && day <= 31;
}
