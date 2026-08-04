// The standard spending categories offered in the Deposit/Withdraw/Transfer
// dropdowns. Kept in one place so every category picker offers the same
// list, and so "My Spending"'s charts group transactions predictably
// instead of splintering into near-duplicate free-text categories.
#pragma once
#include <QStringList>

namespace Categories {
    inline QStringList standard() {
        return {"food", "shopping", "transportation", "bills", "entertainment",
                "health", "rent", "salary", "savings", "general"};
    }
}
