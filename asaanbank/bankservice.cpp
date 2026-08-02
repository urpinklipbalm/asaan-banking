#include "bankservice.h"
#include "utils.h"
#include "validation.h"
#include "fileHandler.h"
#include "smartsave.h"
#include "receipts.h"
#include <algorithm>
#include <cctype>

using BankService::Result;
using BankService::LoginResult;

BankService::LoginResult BankService::attemptLogin(std::vector<Account>& accounts,
                                                     long accountNumber, const std::string& pin) {
    int idx = Utils::findAccountIndex(accounts, accountNumber);
    if (idx == -1) return {false, "No account found with that number.", -1};

    Account& acc = accounts[idx];
    if (acc.status == AccountStatus::CLOSED) return {false, "This account is closed.", -1};
    if (acc.status == AccountStatus::BLOCKED) return {false, "This account is blocked. Please contact the bank.", -1};
    if (acc.failedPinAttempts >= MAX_PIN_ATTEMPTS) {
        return {false, "This account is locked after too many wrong PIN attempts. An admin needs to reset it.", -1};
    }

    if (Utils::verifyPin(pin, acc.pinSalt, acc.pinHash)) {
        acc.failedPinAttempts = 0;
        Utils::refreshDailyWithdrawalWindow(acc);
        FileHandler::saveAllAccounts(accounts);
        return {true, "Login successful.", idx};
    }

    acc.failedPinAttempts++;
    FileHandler::saveAllAccounts(accounts);
    if (acc.failedPinAttempts >= MAX_PIN_ATTEMPTS) {
        return {false, "Too many wrong attempts. This account is now locked.", -1};
    }
    int remaining = MAX_PIN_ATTEMPTS - acc.failedPinAttempts;
    return {false, "Incorrect PIN. " + std::to_string(remaining) + " attempt(s) left.", -1, true};
}

Result BankService::deposit(Account& acc, std::vector<Account>& accounts,
                             std::vector<Transaction>& transactions,
                             double amount, const std::string& category) {
    if (amount <= 0.0) return {false, "Amount must be greater than zero.", false};

    acc.balance += amount;
    SmartSave::applyDepositToGoal(acc, amount, category);

    Transaction t;
    t.transactionId = Utils::nextTransactionId();
    t.accountNumber = acc.accountNumber;
    t.type = TransactionType::DEPOSIT;
    t.amount = amount;
    t.category = category.empty() ? "general" : category;
    t.timestamp = Utils::currentDateTimeString();
    t.resultingBalance = acc.balance;

    FileHandler::saveAllAccounts(accounts);
    FileHandler::appendTransaction(t);
    transactions.push_back(t);
    Receipts::writeReceipt(t, acc);

    return {true, "Deposited " + Utils::formatCurrency(amount) +
                       ". New balance: " + Utils::formatCurrency(acc.balance), false};
}

Result BankService::withdraw(Account& acc, std::vector<Account>& accounts,
                              std::vector<Transaction>& transactions,
                              double amount, const std::string& category, bool confirmLarge) {
    if (amount <= 0.0) return {false, "Amount must be greater than zero.", false};

    Utils::refreshDailyWithdrawalWindow(acc);

    if (amount > acc.balance) return {false, "Insufficient balance.", false};

    if (acc.todayWithdrawalTotal + amount > DAILY_WITHDRAWAL_LIMIT) {
        double remaining = DAILY_WITHDRAWAL_LIMIT - acc.todayWithdrawalTotal;
        if (remaining < 0) remaining = 0;
        return {false, "This exceeds the daily withdrawal limit. Remaining today: " +
                            Utils::formatCurrency(remaining), false};
    }

    if (!confirmLarge && SmartSave::isLargeWithdrawal(amount, acc.balance)) {
        return {false, "That's a large withdrawal - " + Utils::formatCurrency(amount) +
                            " out of your " + Utils::formatCurrency(acc.balance) + " balance.", true};
    }

    acc.balance -= amount;
    acc.todayWithdrawalTotal += amount;

    Transaction t;
    t.transactionId = Utils::nextTransactionId();
    t.accountNumber = acc.accountNumber;
    t.type = TransactionType::WITHDRAWAL;
    t.amount = amount;
    t.category = category.empty() ? "general" : category;
    t.timestamp = Utils::currentDateTimeString();
    t.resultingBalance = acc.balance;

    FileHandler::saveAllAccounts(accounts);
    FileHandler::appendTransaction(t);
    transactions.push_back(t);
    Receipts::writeReceipt(t, acc);

    return {true, "Withdrew " + Utils::formatCurrency(amount) +
                       ". New balance: " + Utils::formatCurrency(acc.balance), false};
}

Result BankService::transfer(Account& source, std::vector<Account>& accounts,
                              std::vector<Transaction>& transactions,
                              long destAccountNumber, double amount,
                              const std::string& category, bool confirmLarge) {
    if (amount <= 0.0) return {false, "Amount must be greater than zero.", false};
    if (destAccountNumber == source.accountNumber) {
        return {false, "You can't transfer to your own account.", false};
    }

    int destIdx = Utils::findAccountIndex(accounts, destAccountNumber);
    if (destIdx == -1) return {false, "Destination account does not exist.", false};

    Account& dest = accounts[destIdx];
    if (dest.status != AccountStatus::ACTIVE) return {false, "Destination account is not active.", false};

    Utils::refreshDailyWithdrawalWindow(source);
    if (amount > source.balance) return {false, "Insufficient balance.", false};
    if (source.todayWithdrawalTotal + amount > DAILY_WITHDRAWAL_LIMIT) {
        return {false, "This exceeds your daily withdrawal limit.", false};
    }

    if (!confirmLarge && SmartSave::isLargeWithdrawal(amount, source.balance)) {
        return {false, "That's a large transfer - " + Utils::formatCurrency(amount) +
                            " out of your " + Utils::formatCurrency(source.balance) + " balance.", true};
    }

    source.balance -= amount;
    source.todayWithdrawalTotal += amount;
    dest.balance += amount;

    long outId = Utils::nextTransactionId();
    long inId = Utils::nextTransactionId();
    std::string now = Utils::currentDateTimeString();
    std::string cat = category.empty() ? "general" : category;

    Transaction outTxn;
    outTxn.transactionId = outId;
    outTxn.accountNumber = source.accountNumber;
    outTxn.type = TransactionType::TRANSFER_OUT;
    outTxn.amount = amount;
    outTxn.category = cat;
    outTxn.timestamp = now;
    outTxn.resultingBalance = source.balance;
    outTxn.linkedTransactionId = inId;

    Transaction inTxn;
    inTxn.transactionId = inId;
    inTxn.accountNumber = dest.accountNumber;
    inTxn.type = TransactionType::TRANSFER_IN;
    inTxn.amount = amount;
    inTxn.category = cat;
    inTxn.timestamp = now;
    inTxn.resultingBalance = dest.balance;
    inTxn.linkedTransactionId = outId;

    FileHandler::saveAllAccounts(accounts);
    FileHandler::appendTransaction(outTxn);
    FileHandler::appendTransaction(inTxn);
    transactions.push_back(outTxn);
    transactions.push_back(inTxn);
    Receipts::writeReceipt(outTxn, source);
    Receipts::writeReceipt(inTxn, dest);

    return {true, "Transferred " + Utils::formatCurrency(amount) + " to account " +
                       Utils::formatAccountNumber(dest.accountNumber) +
                       ". New balance: " + Utils::formatCurrency(source.balance), false};
}

Result BankService::changePin(Account& acc, std::vector<Account>& accounts,
                               const std::string& currentPin, const std::string& newPin,
                               const std::string& confirmNewPin) {
    if (!Utils::verifyPin(currentPin, acc.pinSalt, acc.pinHash)) {
        return {false, "Incorrect current PIN.", false};
    }
    if (!Validation::isValidPin(newPin)) {
        return {false, "PIN must be exactly " + std::to_string(PIN_LENGTH) + " digits.", false};
    }
    if (newPin != confirmNewPin) {
        return {false, "PINs don't match.", false};
    }

    acc.pinSalt = Utils::generateSalt();
    acc.pinHash = Utils::hashPin(newPin, acc.pinSalt);
    FileHandler::saveAllAccounts(accounts);
    return {true, "PIN changed successfully.", false};
}

Result BankService::setSavingsGoal(Account& acc, std::vector<Account>& accounts,
                                    const std::string& name, double target) {
    if (name.empty()) return {false, "Goal name can't be empty.", false};
    if (target <= 0.0) return {false, "Target amount must be greater than zero.", false};

    SmartSave::setGoal(acc, name, target);
    FileHandler::saveAllAccounts(accounts);
    return {true, "Goal set! Deposits tagged \"savings\" will count toward it.", false};
}

std::vector<Transaction> BankService::recentTransactions(const std::vector<Transaction>& all,
                                                           long accountNumber, size_t count) {
    std::vector<Transaction> matching;
    for (const Transaction& t : all) {
        if (t.accountNumber == accountNumber) matching.push_back(t);
    }
    // Newest first: transactions are appended in chronological order, so
    // walk backward from the end.
    std::vector<Transaction> result;
    for (int i = static_cast<int>(matching.size()) - 1; i >= 0 && result.size() < count; i--) {
        result.push_back(matching[i]);
    }
    return result;
}

Result BankService::openAccount(std::vector<Account>& accounts, std::vector<Transaction>& transactions,
                                 const std::string& name, const std::string& phone,
                                 const std::string& address, const std::string& typeStr,
                                 double openingBalance, const std::string& pin,
                                 long& outAccountNumber) {
    if (!Validation::isValidName(name)) return {false, "Enter a valid name (letters and spaces only).", false};
    if (!Validation::isValidPhone(phone)) return {false, "Enter a valid phone number.", false};
    if (!Validation::isValidAccountType(typeStr)) return {false, "Type must be 'savings' or 'current'.", false};
    if (openingBalance < 0.0) return {false, "Opening balance can't be negative.", false};
    if (!Validation::isValidPin(pin)) {
        return {false, "PIN must be exactly " + std::to_string(PIN_LENGTH) + " digits.", false};
    }

    // accountTypeFromString() expects the canonical "SAVINGS"/"CURRENT"
    // form used in the file format; callers may pass either case.
    std::string typeUpper = typeStr;
    std::transform(typeUpper.begin(), typeUpper.end(), typeUpper.begin(),
                    [](unsigned char c) { return std::toupper(c); });

    Account acc;
    acc.accountNumber = Utils::nextAccountNumber();
    acc.holderName = name;
    acc.contactPhone = phone;
    acc.contactAddress = address;
    acc.type = accountTypeFromString(typeUpper);
    acc.pinSalt = Utils::generateSalt();
    acc.pinHash = Utils::hashPin(pin, acc.pinSalt);
    acc.balance = openingBalance;
    acc.status = AccountStatus::ACTIVE;
    acc.lastWithdrawalResetDate = Utils::currentDateString();

    accounts.push_back(acc);
    FileHandler::saveAllAccounts(accounts);

    // The opening balance is logged as an initial deposit so it shows up
    // in the account's history like any other financial activity.
    Transaction t;
    t.transactionId = Utils::nextTransactionId();
    t.accountNumber = acc.accountNumber;
    t.type = TransactionType::DEPOSIT;
    t.amount = openingBalance;
    t.category = "opening balance";
    t.timestamp = Utils::currentDateTimeString();
    t.resultingBalance = acc.balance;
    FileHandler::appendTransaction(t);
    transactions.push_back(t);

    outAccountNumber = acc.accountNumber;
    return {true, "Account created. Account number: " + Utils::formatAccountNumber(acc.accountNumber), false};
}

Result BankService::editAccountDetails(Account& acc, std::vector<Account>& accounts,
                                        const std::string& newName, const std::string& newPhone,
                                        const std::string& newAddress) {
    // Empty string on any field means "keep the existing value" - matches
    // the console's "press Enter to keep" convention. Each field is
    // validated independently: an invalid field is skipped (with a note)
    // rather than aborting the whole edit, so valid fields still go through.
    std::string warnings;
    if (!newName.empty()) {
        if (Validation::isValidName(newName)) acc.holderName = newName;
        else warnings += " Invalid name - kept the old one.";
    }
    if (!newPhone.empty()) {
        if (Validation::isValidPhone(newPhone)) acc.contactPhone = newPhone;
        else warnings += " Invalid phone - kept the old one.";
    }
    if (!newAddress.empty()) acc.contactAddress = newAddress;

    FileHandler::saveAllAccounts(accounts);
    return {true, "Account details updated." + warnings, false};
}

Result BankService::setAccountStatus(Account& acc, std::vector<Account>& accounts, AccountStatus newStatus) {
    acc.status = newStatus;
    FileHandler::saveAllAccounts(accounts);
    return {true, "Status updated to " + accountStatusToString(newStatus) + ".", false};
}

Result BankService::resetPinAndClearLockout(Account& acc, std::vector<Account>& accounts,
                                             const std::string& newPin) {
    if (!Validation::isValidPin(newPin)) {
        return {false, "PIN must be exactly " + std::to_string(PIN_LENGTH) + " digits.", false};
    }
    acc.pinSalt = Utils::generateSalt();
    acc.pinHash = Utils::hashPin(newPin, acc.pinSalt);
    acc.failedPinAttempts = 0;
    FileHandler::saveAllAccounts(accounts);
    return {true, "PIN reset and lockout cleared.", false};
}

BankService::EndOfDaySummary BankService::computeEndOfDaySummary(
        const std::vector<Account>& accounts, const std::vector<Transaction>& transactions) {
    EndOfDaySummary summary;
    summary.date = Utils::currentDateString();

    for (const Transaction& t : transactions) {
        if (t.timestamp.substr(0, 10) != summary.date) continue;
        bool isMoneyIn = t.type == TransactionType::DEPOSIT || t.type == TransactionType::TRANSFER_IN;
        if (isMoneyIn) {
            summary.totalDeposits += t.amount;
        } else {
            summary.totalWithdrawals += t.amount;
        }

        // Same transaction, cross-tabulated into the matrix by the
        // owning account's type (row) and money-in/money-out (column).
        int accIdx = Utils::findAccountIndex(accounts, t.accountNumber);
        if (accIdx != -1) {
            int row = static_cast<int>(accounts[accIdx].type); // SAVINGS=0, CURRENT=1
            int col = isMoneyIn ? 0 : 1;
            summary.byTypeMatrix[row][col] += t.amount;
        }
    }

    for (const Account& a : accounts) {
        if (a.status == AccountStatus::ACTIVE) summary.activeAccountCount++;
    }

    return summary;
}

std::vector<Transaction> BankService::accountHistory(const std::vector<Transaction>& all,
                                                       long accountNumber) {
    std::vector<Transaction> matching;
    for (const Transaction& t : all) {
        if (t.accountNumber == accountNumber) matching.push_back(t);
    }
    return matching;
}
