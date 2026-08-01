// Reads and writes accounts.txt and transactions.txt. Both files use a
// pipe-delimited line format with backslash-escaping, so names/addresses
// can contain spaces, commas, etc. freely. accounts.txt is fully rewritten
// after every change; transactions.txt is append-only (records are never
// edited or deleted once written).
#pragma once
#include <vector>
#include <string>
#include "account.h"
#include "transaction.h"

namespace FileHandler {
    inline const std::string ACCOUNTS_FILE = "accounts.txt";
    inline const std::string TRANSACTIONS_FILE = "transactions.txt";

    // Creates both files (empty) if they don't already exist. Safe to call
    // every time the program starts.
    void ensureDataFilesExist();

    std::vector<Account> loadAllAccounts(const std::string& path = ACCOUNTS_FILE);
    bool saveAllAccounts(const std::vector<Account>& accounts, const std::string& path = ACCOUNTS_FILE);

    std::vector<Transaction> loadAllTransactions(const std::string& path = TRANSACTIONS_FILE);
    bool appendTransaction(const Transaction& t, const std::string& path = TRANSACTIONS_FILE);

    // Exposed for testing/inspection; also used directly by the two
    // functions above.
    std::string accountToLine(const Account& a);
    bool lineToAccount(const std::string& line, Account& out);

    std::string transactionToLine(const Transaction& t);
    bool lineToTransaction(const std::string& line, Transaction& out);

    std::string escapeField(const std::string& raw);
    std::string unescapeField(const std::string& field);
    std::vector<std::string> splitEscaped(const std::string& line, char delimiter = '|');
}
