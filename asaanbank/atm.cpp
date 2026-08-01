// The ATM console screen. All actual business logic (validation, balance
// changes, persistence) lives in bankservice.cpp - this file only gathers
// input, calls BankService, and prints the result.
#include "atm.h"
#include "ui.h"
#include "utils.h"
#include "validation.h"
#include "smartsave.h"
#include "bankservice.h"
#include <iostream>
#include <iomanip>

namespace {

// Asks the customer for an optional category; blank input -> "general".
std::string promptCategory() {
    std::string category = UI::readLine("  Category (e.g. food, rent, savings - press Enter to skip): ");
    return category.empty() ? "general" : category;
}

// Prints the "My Spending" screen: category breakdown + goal progress bar,
// built from SmartSave::computeSpendingByCategory (pure data, no console
// dependency - shared with the Qt GUI, which builds its own view from it).
void printMySpendingReport(const Account& acc, const std::vector<Transaction>& all) {
    UI::printHeader("My Spending");

    std::vector<SmartSave::CategoryTotal> totals = SmartSave::computeSpendingByCategory(all, acc.accountNumber);
    if (totals.empty()) {
        UI::printInfo("No spending recorded yet.");
    } else {
        for (const SmartSave::CategoryTotal& ct : totals) {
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

// Prompts for account number + PIN, applying the lockout rule (retrying
// within this call if the PIN is wrong but attempts remain). Returns the
// index into accounts on success, or -1 if login should abort.
int loginFlow(std::vector<Account>& accounts) {
    std::string accNumStr = UI::readNonEmptyLine("  Account Number: ");
    if (!Validation::isValidAccountNumberString(accNumStr)) {
        UI::printError("Account number must be numeric.");
        return -1;
    }
    long accNum = std::stol(accNumStr);

    while (true) {
        std::string pin = UI::readMaskedInput("  PIN: ");
        BankService::LoginResult result = BankService::attemptLogin(accounts, accNum, pin);
        if (result.success) return result.accountIndex;

        UI::printError(result.message);
        if (!result.retryable) return -1;
    }
}

void checkBalance(const Account& acc) {
    UI::printHeader("Balance");
    std::cout << "  Current balance: " << Utils::formatCurrency(acc.balance) << "\n";
}

void doDeposit(Account& acc, std::vector<Account>& accounts, std::vector<Transaction>& transactions) {
    UI::printHeader("Deposit");
    double amount = UI::readPositiveAmount("  Amount to deposit: ");
    std::string category = promptCategory();

    BankService::Result r = BankService::deposit(acc, accounts, transactions, amount, category);
    if (r.success) UI::printSuccess(r.message); else UI::printError(r.message);
}

void doWithdraw(Account& acc, std::vector<Account>& accounts, std::vector<Transaction>& transactions) {
    UI::printHeader("Withdraw");
    double amount = UI::readPositiveAmount("  Amount to withdraw: ");
    std::string category = promptCategory();

    BankService::Result r = BankService::withdraw(acc, accounts, transactions, amount, category, false);
    if (!r.success && r.needsConfirmation) {
        UI::printWarning(r.message);
        if (!UI::confirm("  Are you sure you want to continue?")) {
            UI::printInfo("Withdrawal cancelled.");
            return;
        }
        r = BankService::withdraw(acc, accounts, transactions, amount, category, true);
    }
    if (r.success) UI::printSuccess(r.message); else UI::printError(r.message);
}

void doTransfer(Account& source, std::vector<Account>& accounts, std::vector<Transaction>& transactions) {
    UI::printHeader("Transfer");
    std::string destStr = UI::readNonEmptyLine("  Destination account number: ");
    if (!Validation::isValidAccountNumberString(destStr)) {
        UI::printError("Account number must be numeric.");
        return;
    }
    long destNum = std::stol(destStr);
    double amount = UI::readPositiveAmount("  Amount to transfer: ");
    std::string category = promptCategory();

    BankService::Result r = BankService::transfer(source, accounts, transactions, destNum, amount, category, false);
    if (!r.success && r.needsConfirmation) {
        UI::printWarning(r.message);
        if (!UI::confirm("  Are you sure you want to continue?")) {
            UI::printInfo("Transfer cancelled.");
            return;
        }
        r = BankService::transfer(source, accounts, transactions, destNum, amount, category, true);
    }
    if (r.success) UI::printSuccess(r.message); else UI::printError(r.message);
}

void miniStatement(const Account& acc, const std::vector<Transaction>& transactions) {
    UI::printHeader("Mini Statement (last 10 transactions)");
    UI::printTransactionsTable(BankService::recentTransactions(transactions, acc.accountNumber, 10));
}

void changePin(Account& acc, std::vector<Account>& accounts) {
    UI::printHeader("Change PIN");
    std::string current = UI::readMaskedInput("  Current PIN: ");
    std::string newPin = UI::readMaskedInput("  New PIN (" + std::to_string(PIN_LENGTH) + " digits): ");
    std::string confirmPin = UI::readMaskedInput("  Confirm new PIN: ");

    BankService::Result r = BankService::changePin(acc, accounts, current, newPin, confirmPin);
    if (r.success) UI::printSuccess(r.message); else UI::printError(r.message);
}

void smartSaveSetGoal(Account& acc, std::vector<Account>& accounts) {
    UI::printHeader("Set Savings Goal");
    if (!acc.goalName.empty()) {
        UI::printInfo("Current goal: " + acc.goalName + " (" +
                       Utils::formatCurrency(acc.goalSaved) + " / " +
                       Utils::formatCurrency(acc.goalTarget) + ")");
        if (!UI::confirm("  Replace it with a new goal?")) return;
    }
    std::string name = UI::readNonEmptyLine("  Goal name (e.g. Laptop Fund): ");
    double target = UI::readPositiveAmount("  Target amount: ");

    BankService::Result r = BankService::setSavingsGoal(acc, accounts, name, target);
    if (r.success) UI::printSuccess(r.message); else UI::printError(r.message);
}

// Runs the menu loop for one logged-in customer session.
void runSession(Account& acc, std::vector<Account>& accounts, std::vector<Transaction>& transactions) {
    bool sessionActive = true;
    while (sessionActive) {
        UI::clearScreen();
        UI::printBanner();
        UI::printMenu("ATM - Welcome, " + acc.holderName +
                          " (Acc " + Utils::formatAccountNumber(acc.accountNumber) + ")",
                      {
                          "Check Balance",
                          "Deposit",
                          "Withdraw",
                          "Transfer",
                          "Mini Statement",
                          "Change PIN",
                          "SmartSave - Set Savings Goal",
                          "SmartSave - My Spending Report",
                          "Logout"
                      });
        int choice = UI::readMenuChoice(1, 9);
        switch (choice) {
            case 1: checkBalance(acc); break;
            case 2: doDeposit(acc, accounts, transactions); break;
            case 3: doWithdraw(acc, accounts, transactions); break;
            case 4: doTransfer(acc, accounts, transactions); break;
            case 5: miniStatement(acc, transactions); break;
            case 6: changePin(acc, accounts); break;
            case 7: smartSaveSetGoal(acc, accounts); break;
            case 8: printMySpendingReport(acc, transactions); break;
            case 9: sessionActive = false; UI::printInfo("Logged out. Thank you for banking with us!"); break;
        }
        if (sessionActive) UI::pauseForEnter();
    }
    UI::pauseForEnter();
}

} // namespace

void ATM::run(std::vector<Account>& accounts, std::vector<Transaction>& transactions) {
    bool keepGoing = true;
    while (keepGoing) {
        UI::clearScreen();
        UI::printBanner();
        UI::printHeader("ATM Login");
        int idx = loginFlow(accounts);
        if (idx != -1) {
            runSession(accounts[idx], accounts, transactions);
        } else {
            UI::pauseForEnter();
        }
        keepGoing = UI::confirm("\n  Start another ATM session?");
    }
}
