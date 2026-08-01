#include "receipts.h"

// TODO(Adeena): See STATUS.md, item 3 ("Receipt file generation").
// Format a short text receipt (bank name, transaction ID, masked account
// number, type, amount, category, timestamp, resulting balance - never the
// PIN) and write it to "receipt_<transactionId>.txt". Every call site
// (deposit, withdraw, both transfer legs) already exists in atm.cpp and
// already compiles against this empty stub.
void Receipts::writeReceipt(const Transaction& /*t*/, const Account& /*acc*/) {
    // Intentionally left blank for now.
}
