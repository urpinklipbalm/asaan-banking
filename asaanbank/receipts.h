// Bonus feature: writes a short text receipt to its own file after every
// successful ATM transaction. Every call site (deposit, withdraw, both
// legs of a transfer) lives in bankservice.cpp.
#pragma once
#include "account.h"
#include "transaction.h"

namespace Receipts {
    void writeReceipt(const Transaction& t, const Account& acc);
}
