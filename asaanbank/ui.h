// Console UI toolkit shared by the Admin and ATM modules: colored output,
// the bank banner, menus, validated input helpers, tables, and a progress
// bar. Keeping all of this in one place is what makes the ATM and Admin
// screens look and behave consistently.
#pragma once
#include <string>
#include <vector>
#include "account.h"
#include "transaction.h"

namespace UI {
    void clearScreen();
    void printBanner();                              // big "ASAAN BANK" banner
    void printHeader(const std::string& title);       // boxed section title
    void printDivider(int width = 60);

    void printSuccess(const std::string& msg);
    void printError(const std::string& msg);
    void printWarning(const std::string& msg);
    void printInfo(const std::string& msg);

    // Prints a numbered menu (title + options); does not read input itself.
    void printMenu(const std::string& title, const std::vector<std::string>& options);

    // Re-prompts until the user enters an integer in [minVal, maxVal].
    int readMenuChoice(int minVal, int maxVal);

    std::string readNonEmptyLine(const std::string& prompt);
    std::string readLine(const std::string& prompt); // may return "" (used for optional fields)
    double readPositiveAmount(const std::string& prompt);
    std::string readMaskedInput(const std::string& prompt); // echoes '*' per character
    bool confirm(const std::string& question);       // re-prompts until y/n
    void pauseForEnter();

    std::string formatCurrency(double amount);        // "Rs. 12,345.00"
    void printProgressBar(double current, double target, int widthChars = 30);

    void printAccountsTable(const std::vector<Account>& accounts);
    void printTransactionsTable(const std::vector<Transaction>& transactions);
}
