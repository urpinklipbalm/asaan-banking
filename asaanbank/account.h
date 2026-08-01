// Account: the record for one bank customer. Shared by the Admin and ATM
// modules, and persisted to accounts.txt via fileHandler.
#pragma once
#include <string>

enum class AccountType { SAVINGS, CURRENT };
enum class AccountStatus { ACTIVE, BLOCKED, CLOSED };

struct Account {
    long accountNumber = 0;
    std::string holderName;
    std::string contactPhone;
    std::string contactAddress;
    AccountType type = AccountType::SAVINGS;

    // PIN is never stored as plain text: pinHash is a salted hash of the
    // PIN, pinSalt is the random salt used to produce it (see utils.h).
    std::string pinHash;
    std::string pinSalt;

    double balance = 0.0;
    AccountStatus status = AccountStatus::ACTIVE;

    // Lockout tracking: too many wrong PINs in a row blocks ATM login until
    // an admin resets the counter.
    int failedPinAttempts = 0;

    // Daily withdrawal limit tracking. todayWithdrawalTotal resets to 0 the
    // first time the account is touched on a new calendar day (see
    // Utils::refreshDailyWithdrawalWindow in atm.cpp).
    double todayWithdrawalTotal = 0.0;
    std::string lastWithdrawalResetDate; // "YYYY-MM-DD"

    // SmartSave: one optional savings goal at a time. goalName is empty
    // when no goal is set.
    std::string goalName;
    double goalTarget = 0.0;
    double goalSaved = 0.0;
};

std::string accountTypeToString(AccountType t);
AccountType accountTypeFromString(const std::string& s);
std::string accountStatusToString(AccountStatus s);
AccountStatus accountStatusFromString(const std::string& s);
