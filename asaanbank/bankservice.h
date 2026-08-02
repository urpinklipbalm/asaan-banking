// BankService: every account/transaction operation, with no console I/O
// and no Qt dependency. Both the console (atm.cpp/admin.cpp) and the Qt
// GUI call these same functions, so the business rules (and any bug fixes
// to them) live in exactly one place instead of being duplicated per
// front end.
//
// Each operation validates its inputs, applies the change in memory,
// persists it via FileHandler, and returns a Result describing what
// happened. Callers (console or GUI) are responsible for gathering input
// and displaying Result::message - this layer never reads from stdin or
// prints anything itself.
#pragma once
#include <string>
#include <vector>
#include "account.h"
#include "transaction.h"

namespace BankService {

struct Result {
    bool success = false;
    std::string message; // human-readable success or error message
    // True only for a withdraw()/transfer() call that was rejected purely
    // because it's a large amount awaiting confirmation - the caller
    // should ask the user "are you sure?" and, if yes, call again with
    // confirmLarge = true (same amount/category).
    bool needsConfirmation = false;
};

struct LoginResult {
    bool success = false;
    std::string message;
    int accountIndex = -1;
    // True only for "wrong PIN, attempts remain" - worth letting the user
    // retry immediately. False for every other failure (not found,
    // blocked, closed, or just got locked out) - those end the attempt.
    bool retryable = false;
};

// --- ATM operations ---------------------------------------------------

// A single login attempt (not a retry loop - callers decide how many
// times to let the user retry). Updates and persists failedPinAttempts
// either way.
LoginResult attemptLogin(std::vector<Account>& accounts, long accountNumber, const std::string& pin);

Result deposit(Account& acc, std::vector<Account>& accounts, std::vector<Transaction>& transactions,
               double amount, const std::string& category);

Result withdraw(Account& acc, std::vector<Account>& accounts, std::vector<Transaction>& transactions,
                 double amount, const std::string& category, bool confirmLarge);

Result transfer(Account& source, std::vector<Account>& accounts, std::vector<Transaction>& transactions,
                 long destAccountNumber, double amount, const std::string& category, bool confirmLarge);

Result changePin(Account& acc, std::vector<Account>& accounts, const std::string& currentPin,
                  const std::string& newPin, const std::string& confirmNewPin);

Result setSavingsGoal(Account& acc, std::vector<Account>& accounts,
                       const std::string& name, double target);

// Most recent `count` transactions for one account, newest first.
std::vector<Transaction> recentTransactions(const std::vector<Transaction>& all,
                                             long accountNumber, size_t count);

// --- Admin operations ---------------------------------------------------

Result openAccount(std::vector<Account>& accounts, std::vector<Transaction>& transactions,
                    const std::string& name, const std::string& phone, const std::string& address,
                    const std::string& typeStr, double openingBalance, const std::string& pin,
                    long& outAccountNumber);

Result editAccountDetails(Account& acc, std::vector<Account>& accounts, const std::string& newName,
                           const std::string& newPhone, const std::string& newAddress);

Result setAccountStatus(Account& acc, std::vector<Account>& accounts, AccountStatus newStatus);

Result resetPinAndClearLockout(Account& acc, std::vector<Account>& accounts, const std::string& newPin);

struct EndOfDaySummary {
    std::string date;
    double totalDeposits = 0.0;
    double totalWithdrawals = 0.0;
    int activeAccountCount = 0;

    // Today's money-in/money-out, broken down by account type. A plain
    // 2-D array: row = AccountType (0=SAVINGS, 1=CURRENT), column = 0 for
    // money in, 1 for money out. Fixed, known dimensions, so a real
    // matrix rather than a vector<vector<>> fits naturally here.
    double byTypeMatrix[2][2] = {{0.0, 0.0}, {0.0, 0.0}};
};
EndOfDaySummary computeEndOfDaySummary(const std::vector<Account>& accounts,
                                        const std::vector<Transaction>& transactions);

// All transactions for one account, in the order they were recorded.
std::vector<Transaction> accountHistory(const std::vector<Transaction>& all, long accountNumber);

} // namespace BankService
