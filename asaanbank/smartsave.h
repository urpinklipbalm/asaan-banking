// SmartSave: the bank's added feature on top of the required transaction
// system. Lets a customer tag what a transaction was for, track one
// savings goal, and see a simple spending report built entirely from data
// the system already records.
//
// This module is pure data logic - no console I/O - so it's shared as-is
// by both the console app and the Qt GUI. Console-only presentation (the
// category prompt, the printed spending report) lives in atm.cpp; the GUI
// builds its own widgets from the data functions below.
#pragma once
#include <string>
#include <vector>
#include "account.h"
#include "transaction.h"

namespace SmartSave {
    // Sets a new goal (replaces any existing one, resets progress to 0).
    void setGoal(Account& acc, const std::string& name, double target);

    // Call after a successful deposit; increments acc.goalSaved only when
    // a goal is active and the deposit was tagged "savings".
    void applyDepositToGoal(Account& acc, double amount, const std::string& category);

    // True if amount is at least LARGE_WITHDRAWAL_PERCENT of balanceBefore
    // (see utils.h) — used to trigger the "are you sure?" confirmation.
    bool isLargeWithdrawal(double amount, double balanceBefore);

    struct CategoryTotal {
        std::string category;
        double totalAmount = 0.0;
        int count = 0;
    };

    // Breaks down this account's transactions by category.
    std::vector<CategoryTotal> computeSpendingByCategory(const std::vector<Transaction>& all,
                                                          long accountNumber);
}
