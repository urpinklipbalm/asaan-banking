// Transaction: one financial event on one account. Transfers create two
// linked Transaction records (a TRANSFER_OUT on the sender, a TRANSFER_IN
// on the receiver), tied together via linkedTransactionId.
#pragma once
#include <string>

enum class TransactionType { DEPOSIT, WITHDRAWAL, TRANSFER_IN, TRANSFER_OUT };

struct Transaction {
    long transactionId = 0;
    long accountNumber = 0;
    TransactionType type = TransactionType::DEPOSIT;
    double amount = 0.0;
    std::string category = "general";
    std::string timestamp;        // "YYYY-MM-DD HH:MM:SS"
    double resultingBalance = 0.0;
    long linkedTransactionId = 0; // 0 = not a transfer leg
};

std::string transactionTypeToString(TransactionType t);
TransactionType transactionTypeFromString(const std::string& s);
