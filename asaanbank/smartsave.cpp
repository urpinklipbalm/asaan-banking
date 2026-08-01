#include "smartsave.h"
#include "ui.h"
#include "utils.h"
#include <iostream>
#include <iomanip>

std::string SmartSave::promptCategory() {
    std::string category = UI::readLine("  Category (e.g. food, rent, savings - press Enter to skip): ");
    return category.empty() ? "general" : category;
}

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

void SmartSave::showMySpendingReport(const Account& acc, const std::vector<Transaction>& all) {
    UI::printHeader("My Spending");

    std::vector<CategoryTotal> totals = computeSpendingByCategory(all, acc.accountNumber);
    if (totals.empty()) {
        UI::printInfo("No spending recorded yet.");
    } else {
        for (const CategoryTotal& ct : totals) {
            std::cout << "  " << std::left << std::setw(14) << ct.category
                       << Utils::formatCurrency(ct.totalAmount)
                       << "  (" << ct.count << " transaction" << (ct.count == 1 ? "" : "s") << ")\n";
        }
    }

    std::cout << "\n";
    if (acc.goalName.empty()) {
        UI::printInfo("No savings goal set yet. Set one from the SmartSave menu.");
    } else {
        std::cout << "  Goal: " << acc.goalName << "  ("
                   << Utils::formatCurrency(acc.goalSaved) << " / "
                   << Utils::formatCurrency(acc.goalTarget) << ")\n";
        UI::printProgressBar(acc.goalSaved, acc.goalTarget);
    }
}
