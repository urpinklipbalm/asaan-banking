#include "receipts.h"
#include "utils.h"
#include <fstream>

namespace {

// Masks all but the last 3 digits of an account number, e.g. "100007" -> "***007".
std::string maskAccountNumber(long accountNumber) {
    std::string full = Utils::formatAccountNumber(accountNumber);
    if (full.size() <= 3) return full;
    return std::string(full.size() - 3, '*') + full.substr(full.size() - 3);
}

} // namespace

void Receipts::writeReceipt(const Transaction& t, const Account& acc) {
    std::ofstream file("receipt_" + std::to_string(t.transactionId) + ".txt");
    file << "========================================\n";
    file << "     ASAAN BANK - TRANSACTION RECEIPT\n";
    file << "========================================\n";
    file << "Transaction ID:    " << t.transactionId << "\n";
    file << "Account Number:    " << maskAccountNumber(acc.accountNumber) << "\n";
    file << "Account Holder:    " << acc.holderName << "\n";
    file << "Type:              " << transactionTypeToString(t.type) << "\n";
    file << "Amount:            " << Utils::formatCurrency(t.amount) << "\n";
    file << "Category:          " << t.category << "\n";
    file << "Date/Time:         " << t.timestamp << "\n";
    file << "Resulting Balance: " << Utils::formatCurrency(t.resultingBalance) << "\n";
    file << "========================================\n";
    file << "     Thank you for banking with us!\n";
    file << "========================================\n";
}
