#include "fileHandler.h"
#include <fstream>
#include <sstream>
#include <iostream>

std::string FileHandler::escapeField(const std::string& raw) {
    std::string out;
    for (char c : raw) {
        if (c == '\\')      out += "\\\\";
        else if (c == '|')  out += "\\p";
        else if (c == '\n') out += "\\n";
        else                out += c;
    }
    return out;
}

std::string FileHandler::unescapeField(const std::string& field) {
    std::string out;
    for (size_t i = 0; i < field.size(); i++) {
        if (field[i] == '\\' && i + 1 < field.size()) {
            char next = field[i + 1];
            if (next == '\\')      { out += '\\'; i++; }
            else if (next == 'p')  { out += '|';  i++; }
            else if (next == 'n')  { out += '\n'; i++; }
            else                     out += field[i];
        } else {
            out += field[i];
        }
    }
    return out;
}

std::vector<std::string> FileHandler::splitEscaped(const std::string& line, char delimiter) {
    std::vector<std::string> fields;
    std::string current;
    bool escaping = false;
    for (char c : line) {
        if (escaping) {
            current += c;
            escaping = false;
        } else if (c == '\\') {
            current += c;
            escaping = true;
        } else if (c == delimiter) {
            fields.push_back(unescapeField(current));
            current.clear();
        } else {
            current += c;
        }
    }
    fields.push_back(unescapeField(current));
    return fields;
}

void FileHandler::ensureDataFilesExist() {
    std::ofstream accFile(ACCOUNTS_FILE, std::ios::app);
    std::ofstream txnFile(TRANSACTIONS_FILE, std::ios::app);
}

// --- Account <-> line -------------------------------------------------

std::string FileHandler::accountToLine(const Account& a) {
    std::ostringstream oss;
    oss << a.accountNumber << '|'
        << escapeField(a.holderName) << '|'
        << escapeField(a.contactPhone) << '|'
        << escapeField(a.contactAddress) << '|'
        << accountTypeToString(a.type) << '|'
        << a.pinHash << '|'
        << a.pinSalt << '|'
        << a.balance << '|'
        << accountStatusToString(a.status) << '|'
        << a.failedPinAttempts << '|'
        << a.todayWithdrawalTotal << '|'
        << a.lastWithdrawalResetDate << '|'
        << escapeField(a.goalName) << '|'
        << a.goalTarget << '|'
        << a.goalSaved;
    return oss.str();
}

bool FileHandler::lineToAccount(const std::string& line, Account& out) {
    std::vector<std::string> f = splitEscaped(line);
    if (f.size() != 15) return false;
    try {
        out.accountNumber        = std::stol(f[0]);
        out.holderName            = f[1];
        out.contactPhone          = f[2];
        out.contactAddress        = f[3];
        out.type                  = accountTypeFromString(f[4]);
        out.pinHash                = f[5];
        out.pinSalt                = f[6];
        out.balance                = std::stod(f[7]);
        out.status                 = accountStatusFromString(f[8]);
        out.failedPinAttempts      = std::stoi(f[9]);
        out.todayWithdrawalTotal   = std::stod(f[10]);
        out.lastWithdrawalResetDate = f[11];
        out.goalName                = f[12];
        out.goalTarget              = std::stod(f[13]);
        out.goalSaved               = std::stod(f[14]);
    } catch (...) {
        return false;
    }
    return true;
}

// --- Transaction <-> line ----------------------------------------------

std::string FileHandler::transactionToLine(const Transaction& t) {
    std::ostringstream oss;
    oss << t.transactionId << '|'
        << t.accountNumber << '|'
        << transactionTypeToString(t.type) << '|'
        << t.amount << '|'
        << escapeField(t.category) << '|'
        << t.timestamp << '|'
        << t.resultingBalance << '|'
        << t.linkedTransactionId;
    return oss.str();
}

bool FileHandler::lineToTransaction(const std::string& line, Transaction& out) {
    std::vector<std::string> f = splitEscaped(line);
    if (f.size() != 8) return false;
    try {
        out.transactionId       = std::stol(f[0]);
        out.accountNumber       = std::stol(f[1]);
        out.type                = transactionTypeFromString(f[2]);
        out.amount               = std::stod(f[3]);
        out.category             = f[4];
        out.timestamp            = f[5];
        out.resultingBalance     = std::stod(f[6]);
        out.linkedTransactionId  = std::stol(f[7]);
    } catch (...) {
        return false;
    }
    return true;
}

// --- Bulk load/save ------------------------------------------------------

std::vector<Account> FileHandler::loadAllAccounts(const std::string& path) {
    std::vector<Account> accounts;
    std::ifstream file(path);
    std::string line;
    int lineNumber = 0;
    while (std::getline(file, line)) {
        lineNumber++;
        if (line.empty()) continue;
        Account a;
        if (lineToAccount(line, a)) {
            accounts.push_back(a);
        } else {
            std::cerr << "Warning: skipping malformed line " << lineNumber
                       << " in " << path << "\n";
        }
    }
    return accounts;
}

bool FileHandler::saveAllAccounts(const std::vector<Account>& accounts, const std::string& path) {
    std::ofstream file(path, std::ios::trunc);
    if (!file.is_open()) return false;
    for (const Account& a : accounts) {
        file << accountToLine(a) << "\n";
    }
    return true;
}

std::vector<Transaction> FileHandler::loadAllTransactions(const std::string& path) {
    std::vector<Transaction> transactions;
    std::ifstream file(path);
    std::string line;
    int lineNumber = 0;
    while (std::getline(file, line)) {
        lineNumber++;
        if (line.empty()) continue;
        Transaction t;
        if (lineToTransaction(line, t)) {
            transactions.push_back(t);
        } else {
            std::cerr << "Warning: skipping malformed line " << lineNumber
                       << " in " << path << "\n";
        }
    }
    return transactions;
}

bool FileHandler::appendTransaction(const Transaction& t, const std::string& path) {
    std::ofstream file(path, std::ios::app);
    if (!file.is_open()) return false;
    file << transactionToLine(t) << "\n";
    return true;
}
