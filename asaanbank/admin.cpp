// The Admin console screen. All actual business logic (validation,
// account/transaction changes, persistence) lives in bankservice.cpp -
// this file only gathers input, calls BankService, and prints the result.
#include "admin.h"
#include "ui.h"
#include "utils.h"
#include "validation.h"
#include "bankservice.h"
#include <iostream>
#include <cctype>

namespace {

// Prompts for an account number and looks it up. Prints an error and
// returns -1 if the input isn't numeric or no such account exists.
int promptSelectAccount(std::vector<Account>& accounts, const std::string& prompt) {
    std::string s = UI::readNonEmptyLine(prompt);
    if (!Validation::isValidAccountNumberString(s)) {
        UI::printError("Account number must be numeric.");
        return -1;
    }
    int idx = Utils::findAccountIndex(accounts, std::stol(s));
    if (idx == -1) {
        UI::printError("No account found with that number.");
    }
    return idx;
}

void openAccount(std::vector<Account>& accounts, std::vector<Transaction>& transactions) {
    UI::printHeader("Open New Account");

    std::string name;
    do {
        name = UI::readNonEmptyLine("  Customer name: ");
        if (!Validation::isValidName(name)) UI::printError("Enter a valid name (letters and spaces only).");
    } while (!Validation::isValidName(name));

    std::string phone;
    do {
        phone = UI::readNonEmptyLine("  Phone number: ");
        if (!Validation::isValidPhone(phone)) UI::printError("Enter a valid phone number.");
    } while (!Validation::isValidPhone(phone));

    std::string address = UI::readNonEmptyLine("  Address: ");

    std::string typeStr;
    do {
        typeStr = UI::readNonEmptyLine("  Account type (savings/current): ");
        if (!Validation::isValidAccountType(typeStr)) UI::printError("Type must be 'savings' or 'current'.");
    } while (!Validation::isValidAccountType(typeStr));

    double openingBalance = UI::readPositiveAmount("  Opening balance: ");

    std::string pin;
    do {
        pin = UI::readMaskedInput("  Set initial PIN (" + std::to_string(PIN_LENGTH) + " digits): ");
        if (!Validation::isValidPin(pin)) UI::printError("PIN must be exactly " + std::to_string(PIN_LENGTH) + " digits.");
    } while (!Validation::isValidPin(pin));

    long newAccountNumber = 0;
    BankService::Result r = BankService::openAccount(accounts, transactions, name, phone, address,
                                                       typeStr, openingBalance, pin, newAccountNumber);
    if (r.success) UI::printSuccess(r.message); else UI::printError(r.message);
}

void viewOneAccount(std::vector<Account>& accounts) {
    UI::printHeader("View Account");
    int idx = promptSelectAccount(accounts, "  Account number: ");
    if (idx == -1) return;
    UI::printAccountsTable({accounts[idx]});
}

void viewAllAccounts(std::vector<Account>& accounts) {
    UI::printHeader("All Accounts");
    UI::printAccountsTable(accounts);
}

void editAccount(std::vector<Account>& accounts) {
    UI::printHeader("Edit Account Details");
    int idx = promptSelectAccount(accounts, "  Account number: ");
    if (idx == -1) return;
    Account& acc = accounts[idx];

    std::string name = UI::readLine("  New name (Enter to keep \"" + acc.holderName + "\"): ");
    std::string phone = UI::readLine("  New phone (Enter to keep \"" + acc.contactPhone + "\"): ");
    std::string address = UI::readLine("  New address (Enter to keep \"" + acc.contactAddress + "\"): ");

    BankService::Result r = BankService::editAccountDetails(acc, accounts, name, phone, address);
    if (r.success) UI::printSuccess(r.message); else UI::printError(r.message);
}

void changeAccountStatus(std::vector<Account>& accounts) {
    UI::printHeader("Block / Reactivate / Close Account");
    int idx = promptSelectAccount(accounts, "  Account number: ");
    if (idx == -1) return;
    Account& acc = accounts[idx];

    UI::printInfo("Current status: " + accountStatusToString(acc.status));
    UI::printMenu("Choose new status", {"Active", "Blocked", "Closed", "Cancel"});
    int choice = UI::readMenuChoice(1, 4);
    if (choice == 4) return;

    AccountStatus newStatus = choice == 1 ? AccountStatus::ACTIVE
                             : choice == 2 ? AccountStatus::BLOCKED
                                           : AccountStatus::CLOSED;
    BankService::Result r = BankService::setAccountStatus(acc, accounts, newStatus);
    if (r.success) UI::printSuccess(r.message); else UI::printError(r.message);
}

void resetPinAndClearLockout(std::vector<Account>& accounts) {
    UI::printHeader("Reset PIN / Clear Lockout");
    int idx = promptSelectAccount(accounts, "  Account number: ");
    if (idx == -1) return;
    Account& acc = accounts[idx];

    std::string newPin;
    do {
        newPin = UI::readMaskedInput("  New PIN (" + std::to_string(PIN_LENGTH) + " digits): ");
        if (!Validation::isValidPin(newPin)) UI::printError("PIN must be exactly " + std::to_string(PIN_LENGTH) + " digits.");
    } while (!Validation::isValidPin(newPin));

    BankService::Result r = BankService::resetPinAndClearLockout(acc, accounts, newPin);
    if (r.success) UI::printSuccess(r.message); else UI::printError(r.message);
}

void viewAccountHistory(std::vector<Account>& accounts, const std::vector<Transaction>& transactions) {
    UI::printHeader("Transaction History - Single Account");
    int idx = promptSelectAccount(accounts, "  Account number: ");
    if (idx == -1) return;
    UI::printTransactionsTable(BankService::accountHistory(transactions, accounts[idx].accountNumber));
}

void viewBankWideHistory(const std::vector<Transaction>& transactions) {
    UI::printHeader("Transaction History - Whole Bank");
    UI::printTransactionsTable(transactions);
}

void endOfDaySummary(std::vector<Account>& accounts, const std::vector<Transaction>& transactions) {
    UI::printHeader("End-of-Day Summary");
    BankService::EndOfDaySummary s = BankService::computeEndOfDaySummary(accounts, transactions);

    std::cout << "  Date: " << s.date << "\n";
    std::cout << "  Total deposits today:    " << Utils::formatCurrency(s.totalDeposits) << "\n";
    std::cout << "  Total withdrawals today: " << Utils::formatCurrency(s.totalWithdrawals) << "\n";
    std::cout << "  Active accounts:         " << s.activeAccountCount << "\n";

    std::cout << "\n  By account type:\n";
    std::cout << "                Money In        Money Out\n";
    std::cout << "  Savings       " << Utils::formatCurrency(s.byTypeMatrix[0][0])
               << "        " << Utils::formatCurrency(s.byTypeMatrix[0][1]) << "\n";
    std::cout << "  Current       " << Utils::formatCurrency(s.byTypeMatrix[1][0])
               << "        " << Utils::formatCurrency(s.byTypeMatrix[1][1]) << "\n";
}

// --- Bonus features ---------------------------------------------------

// Lowercases a copy of s, for case-insensitive category matching.
std::string toLowerCopy(const std::string& s) {
    std::string out = s;
    for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

// Filters transactions by an optional category substring (case-insensitive)
// and/or an optional "YYYY-MM-DD" date range, then displays the results.
void searchFilterTransactions(std::vector<Transaction>& transactions) {
    UI::printHeader("Search / Filter Transactions");

    std::string category = UI::readLine("  Category contains (Enter to skip): ");

    std::string fromDate;
    do {
        fromDate = UI::readLine("  From date YYYY-MM-DD (Enter to skip): ");
        if (!fromDate.empty() && !Validation::isValidDateString(fromDate))
            UI::printError("Enter a valid date (YYYY-MM-DD) or leave blank.");
    } while (!fromDate.empty() && !Validation::isValidDateString(fromDate));

    std::string toDate;
    do {
        toDate = UI::readLine("  To date YYYY-MM-DD (Enter to skip): ");
        if (!toDate.empty() && !Validation::isValidDateString(toDate))
            UI::printError("Enter a valid date (YYYY-MM-DD) or leave blank.");
    } while (!toDate.empty() && !Validation::isValidDateString(toDate));

    std::string categoryLower = toLowerCopy(category);
    std::vector<Transaction> matches;
    for (const Transaction& t : transactions) {
        if (!category.empty() && toLowerCopy(t.category).find(categoryLower) == std::string::npos) continue;
        std::string date = t.timestamp.substr(0, 10); // first 10 chars of "YYYY-MM-DD HH:MM:SS"
        if (!fromDate.empty() && date < fromDate) continue;
        if (!toDate.empty() && date > toDate) continue;
        matches.push_back(t);
    }

    if (matches.empty()) UI::printInfo("No transactions match those filters.");
    else UI::printTransactionsTable(matches);
}

// Lists every account currently locked out (failedPinAttempts >=
// MAX_PIN_ATTEMPTS), then lets the admin pick one and unlock it by setting
// a fresh PIN (reuses the same BankService call as a manual PIN reset).
void reviewLockedAccounts(std::vector<Account>& accounts) {
    UI::printHeader("Review Locked Accounts");

    std::vector<Account> locked;
    for (const Account& acc : accounts) {
        if (acc.failedPinAttempts >= MAX_PIN_ATTEMPTS) locked.push_back(acc);
    }

    if (locked.empty()) {
        UI::printInfo("No locked accounts right now.");
        return;
    }

    UI::printAccountsTable(locked);

    int idx = promptSelectAccount(accounts, "  Account number to unlock: ");
    if (idx == -1) return;
    if (accounts[idx].failedPinAttempts < MAX_PIN_ATTEMPTS) {
        UI::printError("That account isn't locked.");
        return;
    }

    std::string newPin;
    do {
        newPin = UI::readMaskedInput("  New PIN (" + std::to_string(PIN_LENGTH) + " digits): ");
        if (!Validation::isValidPin(newPin)) UI::printError("PIN must be exactly " + std::to_string(PIN_LENGTH) + " digits.");
    } while (!Validation::isValidPin(newPin));

    BankService::Result r = BankService::resetPinAndClearLockout(accounts[idx], accounts, newPin);
    if (r.success) UI::printSuccess(r.message); else UI::printError(r.message);
}

} // namespace

void Admin::runAdminMenu(std::vector<Account>& accounts, std::vector<Transaction>& transactions) {
    bool inAdmin = true;
    while (inAdmin) {
        UI::clearScreen();
        UI::printBanner();
        UI::printMenu("Admin Panel", {
            "Open New Account",
            "View One Account",
            "View All Accounts",
            "Edit Account Details",
            "Block / Reactivate / Close Account",
            "Reset PIN / Clear Lockout",
            "Transaction History - Single Account",
            "Transaction History - Whole Bank",
            "End-of-Day Summary",
            "Search / Filter Transactions",
            "Review Locked Accounts",
            "Back to Main Menu"
        });
        int choice = UI::readMenuChoice(1, 12);
        switch (choice) {
            case 1:  openAccount(accounts, transactions); break;
            case 2:  viewOneAccount(accounts); break;
            case 3:  viewAllAccounts(accounts); break;
            case 4:  editAccount(accounts); break;
            case 5:  changeAccountStatus(accounts); break;
            case 6:  resetPinAndClearLockout(accounts); break;
            case 7:  viewAccountHistory(accounts, transactions); break;
            case 8:  viewBankWideHistory(transactions); break;
            case 9:  endOfDaySummary(accounts, transactions); break;
            case 10: searchFilterTransactions(transactions); break;
            case 11: reviewLockedAccounts(accounts); break;
            case 12: inAdmin = false; break;
        }
        if (inAdmin) UI::pauseForEnter();
    }
}
