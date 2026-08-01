#include "transaction.h"

std::string transactionTypeToString(TransactionType t) {
    switch (t) {
        case TransactionType::DEPOSIT:      return "DEPOSIT";
        case TransactionType::WITHDRAWAL:   return "WITHDRAWAL";
        case TransactionType::TRANSFER_IN:  return "TRANSFER_IN";
        case TransactionType::TRANSFER_OUT: return "TRANSFER_OUT";
    }
    return "DEPOSIT";
}

TransactionType transactionTypeFromString(const std::string& s) {
    if (s == "WITHDRAWAL")   return TransactionType::WITHDRAWAL;
    if (s == "TRANSFER_IN")  return TransactionType::TRANSFER_IN;
    if (s == "TRANSFER_OUT") return TransactionType::TRANSFER_OUT;
    return TransactionType::DEPOSIT;
}
