// Bonus feature (owned by Adeena, see STATUS.md item 3): write a short
// receipt to its own text file after every successful ATM transaction.
// The function signature and every call site already exist and already
// compile against the stub body in receipts.cpp — only the body needs
// filling in.
#pragma once
#include "account.h"
#include "transaction.h"

namespace Receipts {
    void writeReceipt(const Transaction& t, const Account& acc);
}
