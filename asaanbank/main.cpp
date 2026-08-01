// Asaan Bank - entry point. Loads accounts.txt and transactions.txt once
// at startup, then lets the Admin and ATM modules share the same
// in-memory records for the rest of the session (each module persists to
// file immediately after every successful action, so the two are never
// out of sync within a run).
#include "ui.h"
#include "utils.h"
#include "fileHandler.h"
#include "admin.h"
#include "atm.h"
#include <vector>

int main() {
    FileHandler::ensureDataFilesExist();
    std::vector<Account> accounts = FileHandler::loadAllAccounts();
    std::vector<Transaction> transactions = FileHandler::loadAllTransactions();
    Utils::initIdCounters(accounts, transactions);

    bool running = true;
    while (running) {
        UI::clearScreen();
        UI::printBanner();
        UI::printMenu("Main Menu", {
            "Admin Panel",
            "ATM",
            "Exit"
        });
        int choice = UI::readMenuChoice(1, 3);
        switch (choice) {
            case 1: Admin::runAdminMenu(accounts, transactions); break;
            case 2: ATM::run(accounts, transactions); break;
            case 3:
                UI::clearScreen();
                UI::printBanner();
                UI::printInfo("Thank you for using Asaan Bank. Goodbye!");
                running = false;
                break;
        }
    }
    return 0;
}
