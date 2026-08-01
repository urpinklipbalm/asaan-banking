#include "account.h"

std::string accountTypeToString(AccountType t) {
    return t == AccountType::SAVINGS ? "SAVINGS" : "CURRENT";
}

AccountType accountTypeFromString(const std::string& s) {
    return s == "CURRENT" ? AccountType::CURRENT : AccountType::SAVINGS;
}

std::string accountStatusToString(AccountStatus s) {
    switch (s) {
        case AccountStatus::BLOCKED: return "BLOCKED";
        case AccountStatus::CLOSED:  return "CLOSED";
        default:                     return "ACTIVE";
    }
}

AccountStatus accountStatusFromString(const std::string& s) {
    if (s == "BLOCKED") return AccountStatus::BLOCKED;
    if (s == "CLOSED")  return AccountStatus::CLOSED;
    return AccountStatus::ACTIVE;
}
