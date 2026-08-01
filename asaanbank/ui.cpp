#include "ui.h"
#include "validation.h"
#include "utils.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <limits>
#include <cstdlib>

#ifdef _WIN32
    #include <conio.h>
#else
    #include <termios.h>
    #include <unistd.h>
#endif

namespace {
    // ANSI color codes. These render natively on macOS/Linux terminals; on
    // classic Windows cmd.exe they may show as raw escape codes, which is
    // an acceptable degrade for a console course project.
    const std::string RESET   = "\033[0m";
    const std::string BOLD    = "\033[1m";
    const std::string DIM     = "\033[2m";
    const std::string RED     = "\033[31m";
    const std::string GREEN   = "\033[32m";
    const std::string YELLOW  = "\033[33m";
    const std::string BLUE    = "\033[34m";
    const std::string MAGENTA = "\033[35m";
    const std::string CYAN    = "\033[36m";

    // If stdin has been closed (EOF), every getline()/get() call below
    // returns instantly with empty input forever. Without this check, any
    // "keep re-prompting until valid" loop (menu choice, confirm, amount
    // entry, etc.) would spin infinitely instead of failing validation
    // once. Exiting cleanly here is the only sane behavior for a console
    // app with no more input to read.
    void exitIfInputEnded() {
        if (std::cin.eof()) {
            std::cout << "\n\nNo more input to read - exiting.\n";
            std::exit(0);
        }
    }

    std::string statusColor(AccountStatus s) {
        switch (s) {
            case AccountStatus::ACTIVE:  return GREEN;
            case AccountStatus::BLOCKED: return RED;
            case AccountStatus::CLOSED:  return DIM;
        }
        return RESET;
    }
}

void UI::clearScreen() {
#ifdef _WIN32
    std::system("cls");
#else
    std::system("clear");
#endif
}

void UI::printBanner() {
    std::cout << CYAN << BOLD;
    std::cout << "\n";
    std::cout << "   ╔══════════════════════════════════════════════════╗\n";
    std::cout << "   ║                                                    ║\n";
    std::cout << "   ║     █████╗ ███████╗ █████╗  █████╗ ███╗   ██╗     ║\n";
    std::cout << "   ║    ██╔══██╗██╔════╝██╔══██╗██╔══██╗████╗  ██║     ║\n";
    std::cout << "   ║    ███████║███████╗███████║███████║██╔██╗ ██║     ║\n";
    std::cout << "   ║    ██╔══██║╚════██║██╔══██║██╔══██║██║╚██╗██║     ║\n";
    std::cout << "   ║    ██║  ██║███████║██║  ██║██║  ██║██║ ╚████║     ║\n";
    std::cout << "   ║    ╚═╝  ╚═╝╚══════╝╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═══╝     ║\n";
    std::cout << "   ║                                                    ║\n";
    std::cout << "   ║               B  A  N  K                          ║\n";
    std::cout << "   ╚══════════════════════════════════════════════════╝\n";
    std::cout << RESET << DIM << "          simple banking, clearly explained\n" << RESET;
}

void UI::printHeader(const std::string& title) {
    std::cout << "\n" << BLUE << BOLD << "┌─ " << title << " " << RESET << BLUE;
    int fillLen = 56 - static_cast<int>(title.size());
    if (fillLen < 0) fillLen = 0;
    for (int i = 0; i < fillLen; i++) std::cout << "─";
    std::cout << RESET << "\n";
}

void UI::printDivider(int width) {
    std::cout << DIM;
    for (int i = 0; i < width; i++) std::cout << "-";
    std::cout << RESET << "\n";
}

void UI::printSuccess(const std::string& msg) {
    std::cout << GREEN << "  [OK] " << msg << RESET << "\n";
}

void UI::printError(const std::string& msg) {
    std::cout << RED << "  [ERROR] " << msg << RESET << "\n";
}

void UI::printWarning(const std::string& msg) {
    std::cout << YELLOW << "  [!] " << msg << RESET << "\n";
}

void UI::printInfo(const std::string& msg) {
    std::cout << CYAN << "  [i] " << msg << RESET << "\n";
}

void UI::printMenu(const std::string& title, const std::vector<std::string>& options) {
    printHeader(title);
    for (size_t i = 0; i < options.size(); i++) {
        std::cout << "  " << YELLOW << (i + 1) << RESET << ". " << options[i] << "\n";
    }
    printDivider();
}

int UI::readMenuChoice(int minVal, int maxVal) {
    while (true) {
        std::cout << "  Enter choice (" << minVal << "-" << maxVal << "): ";
        std::string line;
        std::getline(std::cin, line);
        exitIfInputEnded();
        line = Utils::trim(line);
        // Cap the length before parsing so a long numeric string (e.g. a
        // phone number typed into the wrong prompt) can't overflow stoi.
        bool numeric = !line.empty() && line.size() <= 6;
        for (char c : line) {
            if (!std::isdigit(static_cast<unsigned char>(c))) { numeric = false; break; }
        }
        if (numeric) {
            int choice = std::stoi(line);
            if (choice >= minVal && choice <= maxVal) return choice;
        }
        printError("Please enter a number between " + std::to_string(minVal) +
                    " and " + std::to_string(maxVal) + ".");
    }
}

std::string UI::readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    std::getline(std::cin, line);
    exitIfInputEnded();
    return Utils::trim(line);
}

std::string UI::readNonEmptyLine(const std::string& prompt) {
    while (true) {
        std::string line = readLine(prompt);
        if (!line.empty()) return line;
        printError("This field can't be empty.");
    }
}

double UI::readPositiveAmount(const std::string& prompt) {
    while (true) {
        std::string line = readLine(prompt);
        double amount = 0.0;
        if (Validation::isValidAmountString(line, amount)) return amount;
        printError("Enter a valid amount greater than 0 (e.g. 500 or 500.00).");
    }
}

std::string UI::readMaskedInput(const std::string& prompt) {
    std::cout << prompt;
    std::string input;

#ifdef _WIN32
    char ch;
    while ((ch = _getch()) != '\r') {
        if (ch == '\b') {
            if (!input.empty()) { input.pop_back(); std::cout << "\b \b"; }
        } else {
            input.push_back(ch);
            std::cout << '*';
        }
    }
#else
    termios oldt{}, newt{};
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO); // keep ISIG enabled so Ctrl+C still works
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    // Read through std::cin (not a raw fd read()) so this shares the same
    // stream buffer as the getline()-based prompts elsewhere - mixing a
    // raw read() with std::cin here would risk the two desyncing.
    char ch;
    while (std::cin.get(ch) && ch != '\n') {
        if (ch == 127 || ch == 8) { // backspace/delete
            if (!input.empty()) { input.pop_back(); std::cout << "\b \b" << std::flush; }
        } else {
            input.push_back(ch);
            std::cout << '*' << std::flush;
        }
    }
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    exitIfInputEnded();
#endif
    std::cout << std::endl;
    return input;
}

bool UI::confirm(const std::string& question) {
    while (true) {
        std::string line = readLine(question + " (y/n): ");
        if (!line.empty()) {
            char c = static_cast<char>(std::tolower(static_cast<unsigned char>(line[0])));
            if (c == 'y') return true;
            if (c == 'n') return false;
        }
        printError("Please answer y or n.");
    }
}

void UI::pauseForEnter() {
    std::cout << DIM << "\nPress Enter to continue..." << RESET;
    std::string discard;
    std::getline(std::cin, discard);
}

std::string UI::formatCurrency(double amount) {
    bool negative = amount < 0;
    if (negative) amount = -amount;

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << amount;
    std::string numStr = oss.str();

    std::string wholePart = numStr.substr(0, numStr.find('.'));
    std::string decimalPart = numStr.substr(numStr.find('.'));

    // Insert a comma every 3 digits from the right, e.g. "1234567" -> "1,234,567".
    std::string grouped;
    int count = 0;
    for (int i = static_cast<int>(wholePart.size()) - 1; i >= 0; i--) {
        grouped = wholePart[i] + grouped;
        count++;
        if (count % 3 == 0 && i != 0) grouped = "," + grouped;
    }

    return std::string("Rs. ") + (negative ? "-" : "") + grouped + decimalPart;
}

void UI::printProgressBar(double current, double target, int widthChars) {
    double percent = 0.0;
    if (target > 0.0) percent = (current / target) * 100.0;
    if (percent > 100.0) percent = 100.0;
    if (percent < 0.0) percent = 0.0;

    int filled = static_cast<int>((percent / 100.0) * widthChars);
    std::cout << "  [" << GREEN;
    for (int i = 0; i < widthChars; i++) {
        std::cout << (i < filled ? "\xE2\x96\x88" : "\xE2\x96\x91"); // filled/unfilled block
    }
    std::cout << RESET << "] " << std::fixed << std::setprecision(1) << percent << "%\n";
}

void UI::printAccountsTable(const std::vector<Account>& accounts) {
    if (accounts.empty()) {
        printInfo("No accounts to show.");
        return;
    }
    std::cout << BOLD
               << std::left << std::setw(10) << "Acc No."
               << std::setw(22) << "Holder"
               << std::setw(10) << "Type"
               << std::right << std::setw(16) << "Balance"
               << "   " << std::left << "Status" << RESET << "\n";
    printDivider(66);
    for (const Account& a : accounts) {
        std::cout << std::left << std::setw(10) << Utils::formatAccountNumber(a.accountNumber)
                   << std::setw(22) << a.holderName
                   << std::setw(10) << accountTypeToString(a.type)
                   << std::right << std::setw(16) << formatCurrency(a.balance)
                   << "   " << statusColor(a.status) << std::left
                   << accountStatusToString(a.status) << RESET << "\n";
    }
}

void UI::printTransactionsTable(const std::vector<Transaction>& transactions) {
    if (transactions.empty()) {
        printInfo("No transactions to show.");
        return;
    }
    std::cout << BOLD
               << std::left << std::setw(6) << "ID"
               << std::setw(10) << "Acc No."
               << std::setw(14) << "Type"
               << std::right << std::setw(14) << "Amount"
               << "  " << std::left << std::setw(12) << "Category"
               << std::setw(20) << "When"
               << std::right << std::setw(14) << "Balance After" << RESET << "\n";
    printDivider(90);
    for (const Transaction& t : transactions) {
        std::cout << std::left << std::setw(6) << t.transactionId
                   << std::setw(10) << Utils::formatAccountNumber(t.accountNumber)
                   << std::setw(14) << transactionTypeToString(t.type)
                   << std::right << std::setw(14) << formatCurrency(t.amount)
                   << "  " << std::left << std::setw(12) << t.category
                   << std::setw(20) << t.timestamp
                   << std::right << std::setw(14) << formatCurrency(t.resultingBalance)
                   << "\n";
    }
}
