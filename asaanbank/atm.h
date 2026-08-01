// The ATM customer screen: login/lockout, balance, deposit, withdraw,
// transfer, mini statement, change PIN, plus the SmartSave menu items.
// Everything else is internal to atm.cpp — run() is the only entry point
// main.cpp needs.
#pragma once
#include <vector>
#include "account.h"
#include "transaction.h"

namespace ATM {
    void run(std::vector<Account>& accounts, std::vector<Transaction>& transactions);
}
