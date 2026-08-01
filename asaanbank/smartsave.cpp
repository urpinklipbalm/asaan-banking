#include "smartsave.h"
#include "utils.h"

void SmartSave::setGoal(Account& acc, const std::string& name, double target) {
    acc.goalName = name;
    acc.goalTarget = target;
    acc.goalSaved = 0.0;
}

void SmartSave::applyDepositToGoal(Account& acc, double amount, const std::string& category) {
    if (acc.goalName.empty()) return;
    if (category != "savings") return;
    acc.goalSaved += amount;
}

bool SmartSave::isLargeWithdrawal(double amount, double balanceBefore) {
    if (balanceBefore <= 0.0) return false;
    double percent = (amount / balanceBefore) * 100.0;
    return percent >= LARGE_WITHDRAWAL_PERCENT;
}

std::vector<SmartSave::CategoryTotal> SmartSave::computeSpendingByCategory(
        const std::vector<Transaction>& all, long accountNumber) {
    std::vector<CategoryTotal> totals;
    for (const Transaction& t : all) {
        if (t.accountNumber != accountNumber) continue;
        if (t.type != TransactionType::WITHDRAWAL && t.type != TransactionType::TRANSFER_OUT) continue;

        bool found = false;
        for (CategoryTotal& ct : totals) {
            if (ct.category == t.category) {
                ct.totalAmount += t.amount;
                ct.count++;
                found = true;
                break;
            }
        }
        if (!found) {
            totals.push_back({t.category, t.amount, 1});
        }
    }
    return totals;
}
