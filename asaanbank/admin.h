// The Admin (bank staff) screen: account management, PIN/lockout admin,
// transaction history views (plus search/filter), locked-account review,
// and the end-of-day summary. Everything else is internal to admin.cpp —
// runAdminMenu() is the only entry point main.cpp needs.
#pragma once
#include <vector>
#include "account.h"
#include "transaction.h"

namespace Admin {
    void runAdminMenu(std::vector<Account>& accounts, std::vector<Transaction>& transactions);
}
