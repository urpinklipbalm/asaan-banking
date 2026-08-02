// Small shared helpers used across the app: current date/time, unique ID
// generation, PIN hashing, string trimming, and account lookup by number.
#pragma once
#include <string>
#include <vector>
#include "account.h"
#include "transaction.h"

// Shared business-rule constants, referenced by validation, atm, and admin.
constexpr int PIN_LENGTH = 4;
constexpr int MAX_PIN_ATTEMPTS = 3;
constexpr double DAILY_WITHDRAWAL_LIMIT = 50000.0;
constexpr double LARGE_WITHDRAWAL_PERCENT = 50.0; // of balance, triggers "are you sure?"

namespace Utils {
    // Accounts start at 100000, transaction IDs start at 1. Call this once
    // at startup with whatever was loaded from file; it scans for the
    // highest existing ID so newly generated IDs never collide, even after
    // a restart.
    void initIdCounters(const std::vector<Account>& accounts,
                         const std::vector<Transaction>& transactions);
    long nextAccountNumber();
    long nextTransactionId();

    // Returns the index of the account with this number, or -1 if none.
    // Implemented as a recursive binary search - accounts are always kept
    // sorted ascending by accountNumber (see nextAccountNumber below), so
    // this is safe and O(log n) instead of a linear scan.
    int findAccountIndex(const std::vector<Account>& accounts, long accountNumber);

    // If the account was last touched on an earlier calendar day, its
    // daily withdrawal counter starts fresh for today. Call this before
    // any withdraw/transfer check and after a successful login.
    void refreshDailyWithdrawalWindow(Account& acc);

    // Zero-padded 6-digit display form, e.g. 100007 -> "100007".
    std::string formatAccountNumber(long accountNumber);

    std::string currentDateString();      // "YYYY-MM-DD"
    std::string currentDateTimeString();  // "YYYY-MM-DD HH:MM:SS"

    std::string trim(const std::string& s);

    // "Rs. 12,345.00" - a pure string formatter (no I/O), shared by the
    // console UI, BankService result messages, and the Qt GUI alike.
    std::string formatCurrency(double amount);

    // PIN hashing: a salted, dependency-free hash. Not cryptographic
    // security, but the PIN itself is never stored or logged anywhere.
    std::string generateSalt();
    std::string hashPin(const std::string& pin, const std::string& salt);
    bool verifyPin(const std::string& pin, const std::string& salt, const std::string& expectedHash);
}
