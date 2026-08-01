#include "atm.h"
#include "ui.h"
#include "utils.h"
#include "validation.h"
#include "fileHandler.h"
#include "smartsave.h"
#include "receipts.h"
#include <cctype>
#include <iostream>

namespace {

// If the account was last touched on an earlier calendar day, the daily
// withdrawal counter starts fresh for today.
void refreshDailyWithdrawalWindow(Account& acc) {
    std::string today = Utils::currentDateString();
    if (acc.lastWithdrawalResetDate != today) {
        acc.todayWithdrawalTotal = 0.0;
        acc.lastWithdrawalResetDate = today;
    }
}

// Also caps length so a garbage/pasted long digit string can't overflow
// std::stol at the call site.
bool isAllDigits(const std::string& s) {
    if (s.empty() || s.size() > 9) return false;
    for (char c : s) {
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    }
    return true;
}

// Prompts for account number + PIN, applying the lockout rule. Returns the
// index into accounts on success, or -1 if login should abort (not found,
// blocked/closed, or just got locked out).
int loginFlow(std::vector<Account>& accounts) {
    std::string accNumStr = UI::readNonEmptyLine("  Account Number: ");
    if (!isAllDigits(accNumStr)) {
        UI::printError("Account number must be numeric.");
        return -1;
    }
    long accNum = std::stol(accNumStr);
    int idx = Utils::findAccountIndex(accounts, accNum);
    if (idx == -1) {
        UI::printError("No account found with that number.");
        return -1;
    }

    Account& acc = accounts[idx];
    if (acc.status == AccountStatus::CLOSED) {
        UI::printError("This account is closed.");
        return -1;
    }
    if (acc.status == AccountStatus::BLOCKED) {
        UI::printError("This account is blocked. Please contact the bank.");
        return -1;
    }
    if (acc.failedPinAttempts >= MAX_PIN_ATTEMPTS) {
        UI::printError("This account is locked after too many wrong PIN attempts.");
        UI::printInfo("An admin needs to reset it before you can log in.");
        return -1;
    }

    while (acc.failedPinAttempts < MAX_PIN_ATTEMPTS) {
        std::string pin = UI::readMaskedInput("  PIN: ");
        if (Utils::verifyPin(pin, acc.pinSalt, acc.pinHash)) {
            acc.failedPinAttempts = 0;
            refreshDailyWithdrawalWindow(acc);
            FileHandler::saveAllAccounts(accounts);
            return idx;
        }

        acc.failedPinAttempts++;
        FileHandler::saveAllAccounts(accounts);

        if (acc.failedPinAttempts >= MAX_PIN_ATTEMPTS) {
            UI::printError("Too many wrong attempts. This account is now locked.");
            UI::printInfo("An admin needs to reset it before you can log in.");
            return -1;
        }
        int remaining = MAX_PIN_ATTEMPTS - acc.failedPinAttempts;
        UI::printError("Incorrect PIN. " + std::to_string(remaining) + " attempt(s) left.");
    }
    return -1;
}

void checkBalance(const Account& acc) {
    UI::printHeader("Balance");
    std::cout << "  Current balance: " << UI::formatCurrency(acc.balance) << "\n";
}

void doDeposit(Account& acc, std::vector<Account>& accounts, std::vector<Transaction>& transactions) {
    UI::printHeader("Deposit");
    double amount = UI::readPositiveAmount("  Amount to deposit: ");
    std::string category = SmartSave::promptCategory();

    acc.balance += amount;
    SmartSave::applyDepositToGoal(acc, amount, category);

    Transaction t;
    t.transactionId = Utils::nextTransactionId();
    t.accountNumber = acc.accountNumber;
    t.type = TransactionType::DEPOSIT;
    t.amount = amount;
    t.category = category;
    t.timestamp = Utils::currentDateTimeString();
    t.resultingBalance = acc.balance;

    FileHandler::saveAllAccounts(accounts);
    FileHandler::appendTransaction(t);
    transactions.push_back(t);
    Receipts::writeReceipt(t, acc);

    UI::printSuccess("Deposited " + UI::formatCurrency(amount) +
                      ". New balance: " + UI::formatCurrency(acc.balance));
}

void doWithdraw(Account& acc, std::vector<Account>& accounts, std::vector<Transaction>& transactions) {
    UI::printHeader("Withdraw");
    refreshDailyWithdrawalWindow(acc);

    double amount = UI::readPositiveAmount("  Amount to withdraw: ");

    if (amount > acc.balance) {
        UI::printError("Insufficient balance.");
        return;
    }
    if (acc.todayWithdrawalTotal + amount > DAILY_WITHDRAWAL_LIMIT) {
        double remaining = DAILY_WITHDRAWAL_LIMIT - acc.todayWithdrawalTotal;
        if (remaining < 0) remaining = 0;
        UI::printError("This exceeds your daily withdrawal limit. Remaining today: " +
                        UI::formatCurrency(remaining));
        return;
    }
    if (SmartSave::isLargeWithdrawal(amount, acc.balance)) {
        UI::printWarning("That's a large withdrawal - " + UI::formatCurrency(amount) +
                          " out of your " + UI::formatCurrency(acc.balance) + " balance.");
        if (!UI::confirm("  Are you sure you want to continue?")) {
            UI::printInfo("Withdrawal cancelled.");
            return;
        }
    }

    std::string category = SmartSave::promptCategory();

    acc.balance -= amount;
    acc.todayWithdrawalTotal += amount;

    Transaction t;
    t.transactionId = Utils::nextTransactionId();
    t.accountNumber = acc.accountNumber;
    t.type = TransactionType::WITHDRAWAL;
    t.amount = amount;
    t.category = category;
    t.timestamp = Utils::currentDateTimeString();
    t.resultingBalance = acc.balance;

    FileHandler::saveAllAccounts(accounts);
    FileHandler::appendTransaction(t);
    transactions.push_back(t);
    Receipts::writeReceipt(t, acc);

    UI::printSuccess("Withdrew " + UI::formatCurrency(amount) +
                      ". New balance: " + UI::formatCurrency(acc.balance));
}

void doTransfer(Account& source, std::vector<Account>& accounts, std::vector<Transaction>& transactions) {
    UI::printHeader("Transfer");
    refreshDailyWithdrawalWindow(source);

    std::string destStr = UI::readNonEmptyLine("  Destination account number: ");
    if (!isAllDigits(destStr)) {
        UI::printError("Account number must be numeric.");
        return;
    }
    long destNum = std::stol(destStr);
    if (destNum == source.accountNumber) {
        UI::printError("You can't transfer to your own account.");
        return;
    }
    int destIdx = Utils::findAccountIndex(accounts, destNum);
    if (destIdx == -1) {
        UI::printError("Destination account does not exist.");
        return;
    }
    Account& dest = accounts[destIdx];
    if (dest.status != AccountStatus::ACTIVE) {
        UI::printError("Destination account is not active.");
        return;
    }

    double amount = UI::readPositiveAmount("  Amount to transfer: ");
    if (amount > source.balance) {
        UI::printError("Insufficient balance.");
        return;
    }
    if (source.todayWithdrawalTotal + amount > DAILY_WITHDRAWAL_LIMIT) {
        UI::printError("This exceeds your daily withdrawal limit.");
        return;
    }
    if (SmartSave::isLargeWithdrawal(amount, source.balance)) {
        UI::printWarning("That's a large transfer - " + UI::formatCurrency(amount) +
                          " out of your " + UI::formatCurrency(source.balance) + " balance.");
        if (!UI::confirm("  Are you sure you want to continue?")) {
            UI::printInfo("Transfer cancelled.");
            return;
        }
    }

    std::string category = SmartSave::promptCategory();

    source.balance -= amount;
    source.todayWithdrawalTotal += amount;
    dest.balance += amount;

    long outId = Utils::nextTransactionId();
    long inId = Utils::nextTransactionId();
    std::string now = Utils::currentDateTimeString();

    Transaction outTxn;
    outTxn.transactionId = outId;
    outTxn.accountNumber = source.accountNumber;
    outTxn.type = TransactionType::TRANSFER_OUT;
    outTxn.amount = amount;
    outTxn.category = category;
    outTxn.timestamp = now;
    outTxn.resultingBalance = source.balance;
    outTxn.linkedTransactionId = inId;

    Transaction inTxn;
    inTxn.transactionId = inId;
    inTxn.accountNumber = dest.accountNumber;
    inTxn.type = TransactionType::TRANSFER_IN;
    inTxn.amount = amount;
    inTxn.category = category;
    inTxn.timestamp = now;
    inTxn.resultingBalance = dest.balance;
    inTxn.linkedTransactionId = outId;

    FileHandler::saveAllAccounts(accounts);
    FileHandler::appendTransaction(outTxn);
    FileHandler::appendTransaction(inTxn);
    transactions.push_back(outTxn);
    transactions.push_back(inTxn);
    Receipts::writeReceipt(outTxn, source);
    Receipts::writeReceipt(inTxn, dest);

    UI::printSuccess("Transferred " + UI::formatCurrency(amount) + " to account " +
                      Utils::formatAccountNumber(dest.accountNumber) +
                      ". New balance: " + UI::formatCurrency(source.balance));
}

void miniStatement(const Account& acc, const std::vector<Transaction>& transactions) {
    UI::printHeader("Mini Statement (last 10 transactions)");
    std::vector<Transaction> recent;
    for (const Transaction& t : transactions) {
        if (t.accountNumber == acc.accountNumber) recent.push_back(t);
    }
    // Newest first: transactions are appended in chronological order, so
    // walk backward from the end.
    std::vector<Transaction> lastTen;
    for (int i = static_cast<int>(recent.size()) - 1; i >= 0 && lastTen.size() < 10; i--) {
        lastTen.push_back(recent[i]);
    }
    UI::printTransactionsTable(lastTen);
}

void changePin(Account& acc, std::vector<Account>& accounts) {
    UI::printHeader("Change PIN");
    std::string current = UI::readMaskedInput("  Current PIN: ");
    if (!Utils::verifyPin(current, acc.pinSalt, acc.pinHash)) {
        UI::printError("Incorrect current PIN.");
        return;
    }
    std::string newPin = UI::readMaskedInput("  New PIN (" + std::to_string(PIN_LENGTH) + " digits): ");
    if (!Validation::isValidPin(newPin)) {
        UI::printError("PIN must be exactly " + std::to_string(PIN_LENGTH) + " digits.");
        return;
    }
    std::string confirmPin = UI::readMaskedInput("  Confirm new PIN: ");
    if (newPin != confirmPin) {
        UI::printError("PINs don't match.");
        return;
    }

    acc.pinSalt = Utils::generateSalt();
    acc.pinHash = Utils::hashPin(newPin, acc.pinSalt);
    FileHandler::saveAllAccounts(accounts);
    UI::printSuccess("PIN changed successfully.");
}

void smartSaveSetGoal(Account& acc, std::vector<Account>& accounts) {
    UI::printHeader("Set Savings Goal");
    if (!acc.goalName.empty()) {
        UI::printInfo("Current goal: " + acc.goalName + " (" +
                       UI::formatCurrency(acc.goalSaved) + " / " +
                       UI::formatCurrency(acc.goalTarget) + ")");
        if (!UI::confirm("  Replace it with a new goal?")) return;
    }
    std::string name = UI::readNonEmptyLine("  Goal name (e.g. Laptop Fund): ");
    double target = UI::readPositiveAmount("  Target amount: ");
    SmartSave::setGoal(acc, name, target);
    FileHandler::saveAllAccounts(accounts);
    UI::printSuccess("Goal set! Deposits tagged \"savings\" will count toward it.");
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
            case 8: SmartSave::showMySpendingReport(acc, transactions); break;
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
