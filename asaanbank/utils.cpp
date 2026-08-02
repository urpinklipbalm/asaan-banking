#include "utils.h"
#include <algorithm>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <random>
#include <cctype>

namespace {
    long g_nextAccountNumber = 100000;
    long g_nextTransactionId = 1;

    // Recursive binary search over accounts[low..high]. Valid because
    // accounts are always in ascending accountNumber order: new accounts
    // always get the next-highest number (see nextAccountNumber below),
    // and the file is rewritten in vector order on every save, so the
    // on-disk order matches creation order too.
    int binarySearchAccounts(const std::vector<Account>& accounts, long target, int low, int high) {
        if (low > high) return -1; // base case: search space is empty, not found
        int mid = low + (high - low) / 2;
        if (accounts[mid].accountNumber == target) return mid;      // base case: found it
        if (accounts[mid].accountNumber < target) {
            return binarySearchAccounts(accounts, target, mid + 1, high); // recurse right half
        }
        return binarySearchAccounts(accounts, target, low, mid - 1);      // recurse left half
    }
}

void Utils::initIdCounters(const std::vector<Account>& accounts,
                            const std::vector<Transaction>& transactions) {
    long maxAccountNumber = 99999; // so the first generated one is 100000
    for (const Account& a : accounts) {
        if (a.accountNumber > maxAccountNumber) maxAccountNumber = a.accountNumber;
    }
    g_nextAccountNumber = maxAccountNumber + 1;

    long maxTransactionId = 0; // so the first generated one is 1
    for (const Transaction& t : transactions) {
        if (t.transactionId > maxTransactionId) maxTransactionId = t.transactionId;
    }
    g_nextTransactionId = maxTransactionId + 1;
}

long Utils::nextAccountNumber() {
    return g_nextAccountNumber++;
}

long Utils::nextTransactionId() {
    return g_nextTransactionId++;
}

int Utils::findAccountIndex(const std::vector<Account>& accounts, long accountNumber) {
    return binarySearchAccounts(accounts, accountNumber, 0, static_cast<int>(accounts.size()) - 1);
}

void Utils::refreshDailyWithdrawalWindow(Account& acc) {
    std::string today = currentDateString();
    if (acc.lastWithdrawalResetDate != today) {
        acc.todayWithdrawalTotal = 0.0;
        acc.lastWithdrawalResetDate = today;
    }
}

std::string Utils::formatAccountNumber(long accountNumber) {
    std::ostringstream oss;
    oss << std::setw(6) << std::setfill('0') << accountNumber;
    return oss.str();
}

std::string Utils::currentDateString() {
    std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    std::ostringstream oss;
    oss << std::put_time(&local, "%Y-%m-%d");
    return oss.str();
}

std::string Utils::currentDateTimeString() {
    std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    std::ostringstream oss;
    oss << std::put_time(&local, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

std::string Utils::trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) start++;
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) end--;
    return s.substr(start, end - start);
}

std::string Utils::generateSalt() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static const char hexChars[] = "0123456789abcdef";
    std::uniform_int_distribution<int> dist(0, 15);
    std::string salt;
    for (int i = 0; i < 6; i++) salt += hexChars[dist(gen)];
    return salt;
}

// Salted polynomial rolling hash with an avalanche mixing step. This is a
// one-way transformation appropriate for course scope (it satisfies "never
// store the PIN as plain text") — it is NOT cryptographically secure and
// should never be used to protect anything beyond a 4-digit classroom PIN.
std::string Utils::hashPin(const std::string& pin, const std::string& salt) {
    std::string combined = salt + pin;
    unsigned long long h = 5381;
    for (unsigned char c : combined) {
        h = h * 131ULL + c;
    }
    h ^= (h >> 17);
    h *= 0xA24BAED4963EE407ULL;
    h ^= (h >> 15);

    std::ostringstream oss;
    oss << std::hex << std::setw(16) << std::setfill('0') << h;
    return oss.str();
}

bool Utils::verifyPin(const std::string& pin, const std::string& salt, const std::string& expectedHash) {
    return hashPin(pin, salt) == expectedHash;
}

std::string Utils::formatCurrency(double amount) {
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
