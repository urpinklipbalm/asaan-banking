#include "admin.h"
#include "ui.h"
#include "utils.h"
#include "validation.h"
#include "fileHandler.h"
#include <iostream>
#include <cctype>
#include <algorithm>

namespace {

// Also caps length so a garbage/pasted long digit string can't overflow
// std::stol at the call site.
bool isAllDigits(const std::string& s) {
    if (s.empty() || s.size() > 9) return false;
    for (char c : s) {
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    }
    return true;
}

// Prompts for an account number and looks it up. Prints an error and
// returns -1 if the input isn't numeric or no such account exists.
int promptSelectAccount(std::vector<Account>& accounts, const std::string& prompt) {
    std::string s = UI::readNonEmptyLine(prompt);
    if (!isAllDigits(s)) {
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

    Account acc;
    acc.accountNumber = Utils::nextAccountNumber();
    acc.holderName = name;
    acc.contactPhone = phone;
    acc.contactAddress = address;
    // accountTypeFromString() expects the canonical "SAVINGS"/"CURRENT"
    // form used in the file format; the prompt above accepts either case.
    std::string typeUpper = typeStr;
    std::transform(typeUpper.begin(), typeUpper.end(), typeUpper.begin(),
                    [](unsigned char c) { return std::toupper(c); });
    acc.type = accountTypeFromString(typeUpper);
    acc.pinSalt = Utils::generateSalt();
    acc.pinHash = Utils::hashPin(pin, acc.pinSalt);
    acc.balance = openingBalance;
    acc.status = AccountStatus::ACTIVE;
    acc.lastWithdrawalResetDate = Utils::currentDateString();

    accounts.push_back(acc);
    FileHandler::saveAllAccounts(accounts);

    // The opening balance is logged as an initial deposit so it shows up
    // in the account's history like any other financial activity.
    Transaction t;
    t.transactionId = Utils::nextTransactionId();
    t.accountNumber = acc.accountNumber;
    t.type = TransactionType::DEPOSIT;
    t.amount = openingBalance;
    t.category = "opening balance";
    t.timestamp = Utils::currentDateTimeString();
    t.resultingBalance = acc.balance;
    FileHandler::appendTransaction(t);
    transactions.push_back(t);

    UI::printSuccess("Account created. Account number: " + Utils::formatAccountNumber(acc.accountNumber));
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
    if (!name.empty()) {
        if (Validation::isValidName(name)) acc.holderName = name;
        else UI::printError("Invalid name - keeping the old one.");
    }

    std::string phone = UI::readLine("  New phone (Enter to keep \"" + acc.contactPhone + "\"): ");
    if (!phone.empty()) {
        if (Validation::isValidPhone(phone)) acc.contactPhone = phone;
        else UI::printError("Invalid phone - keeping the old one.");
    }

    std::string address = UI::readLine("  New address (Enter to keep \"" + acc.contactAddress + "\"): ");
    if (!address.empty()) acc.contactAddress = address;

    FileHandler::saveAllAccounts(accounts);
    UI::printSuccess("Account details updated.");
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
    acc.status = newStatus;
    FileHandler::saveAllAccounts(accounts);
    UI::printSuccess("Status updated to " + accountStatusToString(newStatus) + ".");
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

    acc.pinSalt = Utils::generateSalt();
    acc.pinHash = Utils::hashPin(newPin, acc.pinSalt);
    acc.failedPinAttempts = 0;
    FileHandler::saveAllAccounts(accounts);
    UI::printSuccess("PIN reset and lockout cleared.");
}

void viewAccountHistory(std::vector<Account>& accounts, const std::vector<Transaction>& transactions) {
    UI::printHeader("Transaction History - Single Account");
    int idx = promptSelectAccount(accounts, "  Account number: ");
    if (idx == -1) return;

    std::vector<Transaction> matching;
    for (const Transaction& t : transactions) {
        if (t.accountNumber == accounts[idx].accountNumber) matching.push_back(t);
    }
    UI::printTransactionsTable(matching);
}

void viewBankWideHistory(const std::vector<Transaction>& transactions) {
    UI::printHeader("Transaction History - Whole Bank");
    UI::printTransactionsTable(transactions);
}

void endOfDaySummary(std::vector<Account>& accounts, const std::vector<Transaction>& transactions) {
    UI::printHeader("End-of-Day Summary");
    std::string today = Utils::currentDateString();

    double totalDeposits = 0.0;
    double totalWithdrawals = 0.0;
    for (const Transaction& t : transactions) {
        if (t.timestamp.substr(0, 10) != today) continue;
        if (t.type == TransactionType::DEPOSIT || t.type == TransactionType::TRANSFER_IN) {
            totalDeposits += t.amount;
        } else {
            totalWithdrawals += t.amount;
        }
    }

    int activeCount = 0;
    for (const Account& a : accounts) {
        if (a.status == AccountStatus::ACTIVE) activeCount++;
    }

    std::cout << "  Date: " << today << "\n";
    std::cout << "  Total deposits today:    " << UI::formatCurrency(totalDeposits) << "\n";
    std::cout << "  Total withdrawals today: " << UI::formatCurrency(totalWithdrawals) << "\n";
    std::cout << "  Active accounts:         " << activeCount << "\n";
}

// --- Bonus features left for Adeena (see STATUS.md) ------------------------

// TODO(Adeena): See STATUS.md, item 1 ("Transaction search/filter").
// Filter `transactions` by category and/or date range (use
// Validation::isValidDateString for the date input) and display the
// results with UI::printTransactionsTable - both already exist, this is
// pure filter-and-display logic.
void searchFilterTransactions(std::vector<Transaction>& /*transactions*/) {
    UI::printHeader("Search / Filter Transactions");
    UI::printInfo("Coming soon - see STATUS.md item 1 for what's left to build here.");
}

// TODO(Adeena): See STATUS.md, item 2 ("Review locked accounts").
// List every account where failedPinAttempts >= MAX_PIN_ATTEMPTS (from
// utils.h) using UI::printAccountsTable, then let the admin pick one and
// call the existing resetPinAndClearLockout() logic above to unlock it.
void reviewLockedAccounts(std::vector<Account>& /*accounts*/) {
    UI::printHeader("Review Locked Accounts");
    UI::printInfo("Coming soon - see STATUS.md item 2 for what's left to build here.");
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
