# FOCP Course Concepts -> Where They're Used in Asaan Bank

This maps every topic from the semester's lesson plan to the actual place it's used in this
project - not a checklist written after the fact, but the real reason several design choices
were made the way they were (e.g. `findAccountIndex` is a *recursive binary search* specifically
so recursion has a genuine, justified use instead of being bolted on). Written for viva prep: if
you're asked "where did you use X", this is the answer, with exact files and functions.

All paths are relative to `asaanbank/` unless stated otherwise (`gui/...` paths are inside
`asaanbank/gui/`).

---

## Week 1

### Lecture 3 - Basic structure of a C++ program
`main.cpp` and `gui/main.cpp` are the two entry points: `#include`s, a `main()` function, a
`return 0;`. Everything else in the project is organized around that same basic shape - one
`.h`/`.cpp` pair per module, each with its own clear job.

### Lecture 4 - Variables, data types, basic input/output
- Data types: `Account` and `Transaction` (`account.h`, `transaction.h`) use `long` (account/
  transaction IDs), `double` (money), `std::string` (names, categories), and `enum class`
  (`AccountType`, `AccountStatus`, `TransactionType`).
- Input/output: `std::cin`/`std::cout` throughout `ui.cpp` (console) and the `QLineEdit`/
  `QLabel` widgets throughout `gui/` (GUI) are the same idea - read a value in, show a value out
  - implemented twice for two different front ends over the same data.

### Lecture 5 - Arithmetic operators, including modulo
- **Modulo:** `Utils::formatCurrency` (`utils.cpp`) uses `count % 3 == 0` to insert a comma every
  three digits when formatting money (`"1234567"` -> `"1,234,567"`).
- Division: `Utils::binarySearchAccounts` (`utils.cpp`) computes the midpoint as
  `low + (high - low) / 2`; `SmartSave::isLargeWithdrawal` (`smartsave.cpp`) computes
  `(amount / balanceBefore) * 100.0`.

### Lecture 6 - Arithmetic expressions / precedence
`BankService::withdraw` (`bankservice.cpp`) checks
`acc.todayWithdrawalTotal + amount > DAILY_WITHDRAWAL_LIMIT` - addition evaluated before the
comparison, exactly the precedence rule this lecture covers. The goal-progress percentage in
`AtmDashboardPage::refresh` (`gui/AtmDashboardPage.cpp`) is the same pattern:
`(acc.goalSaved / acc.goalTarget) * 100.0`.

---

## Week 2

### Lecture 7 - Algorithms, flowcharts, pseudocode
The project's build plan (see the repo's planning notes) laid out each feature as a numbered
algorithm before it was coded - e.g. the transfer algorithm: *validate source is active -> check
destination exists and is active -> check balance and daily limit -> debit source -> credit
destination -> log two linked transaction records -> persist.* `BankService::transfer`
(`bankservice.cpp`) is that pseudocode typed up as C++, in the same order.

### Lecture 8/9 - Control structures: if-else, else-if, switch, ternary
- **if / else-if chains:** every `BankService::*` function is a sequence of validation checks
  (see `BankService::withdraw` for a clean example: amount > 0, then balance, then daily limit,
  then large-withdrawal confirmation).
- **switch:** `Admin::runAdminMenu` (`admin.cpp`) and `ATM::run`'s `runSession`
  (`atm.cpp`) both dispatch the numbered menu with `switch (choice)`. `accountStatusToString`
  (`account.cpp`) and `transactionTypeToString` (`transaction.cpp`) switch on an `enum class` to
  pick the right string.
- **Ternary:** `Admin::changeAccountStatus` (`admin.cpp`) picks the new status with a chained
  ternary: `choice == 1 ? ACTIVE : choice == 2 ? BLOCKED : CLOSED`. The GUI's `StatusDialog.cpp`
  does the same thing from a `QComboBox` index.

### Lecture 10/11/12 - while, do-while, for loops
- **while:** `ATM::run` (`atm.cpp`) loops `while (keepGoing)` to offer another ATM session;
  the login PIN retry in `loginFlow` loops `while (acc.failedPinAttempts < MAX_PIN_ATTEMPTS)`.
- **do-while:** `Admin::openAccount` (`admin.cpp`) repeats each input prompt with
  `do { ... } while (!Validation::isValidX(...));` - five separate do-while loops, one per field,
  so a bad entry just re-asks instead of aborting the whole form.
- **for:** classic index-based `for` loops appear in `UI::printAccountsTable`/
  `printTransactionsTable` (`ui.cpp`) and the id-counter scan in `Utils::initIdCounters`
  (`utils.cpp`); range-based `for (const auto& x : container)` is used almost everywhere else
  (a more modern for-loop form built on the same idea).

### Lecture 13 - Nested loops
`SmartSave::computeSpendingByCategory` (`smartsave.cpp`) has two, back to back: an outer loop
over every transaction, with an inner loop checking it against categories already seen (to
accumulate totals); then a second outer/inner pair for the selection sort right after it (see
Lecture 27 below).

### Lecture 14 - break and continue
`FileHandler::loadAllAccounts`/`loadAllTransactions` (`fileHandler.cpp`) use
`if (line.empty()) continue;` to skip blank lines. `SmartSave::computeSpendingByCategory`
(`smartsave.cpp`) uses `continue` to skip transactions on other accounts, and `break` once it
finds the matching category to add to.

### Lecture 15 - Switch statement
Covered under Lecture 8/9 above (it's the same lecture pair in the plan).

---

## Week 3

### Lecture 16/17/18 - Functions: modular/procedural programming, user-defined vs library
The whole codebase is organized as small, named, single-purpose functions grouped into
namespaces by responsibility: `Validation::*`, `Utils::*`, `FileHandler::*`, `BankService::*`,
`SmartSave::*`, `UI::*`. That grouping *is* modular programming - `bankservice.cpp` alone has no
idea the console or the GUI exist, it just exposes functions the caller decides how to use.
User-defined functions (`Utils::hashPin`, `BankService::deposit`, ...) sit right next to library
functions from the standard library (`std::stod`, `std::getline`, `std::to_string`) throughout.

### Lecture 19 - Function prototypes (return value & parameters)
Every module's `.h` file is nothing but function prototypes - e.g. `validation.h`,
`bankservice.h`, `fileHandler.h` - separated from their implementations in the matching `.cpp`.
That header/source split is exactly the prototype-then-define pattern from this lecture, just
applied consistently across ~12 files instead of one.

### Lecture 20 - Scope: local vs global variables
`utils.cpp` keeps `g_nextAccountNumber` and `g_nextTransactionId` in an anonymous namespace at
file scope - the practical C++ version of a "global" restricted to one file, incremented by
`Utils::nextAccountNumber()`/`nextTransactionId()` and never touched directly from outside. Every
other variable in the project (`idx`, `amount`, `acc`, ...) is local to the function it's
declared in and disappears when that function returns.

### Lecture 21 - Function calls: by value vs by reference
`BankService::deposit(Account& acc, std::vector<Account>& accounts, ..., double amount, ...)`
(`bankservice.cpp`) is a clean side-by-side example: `Account& acc` and `vector<Account>&
accounts` are **by reference** (so the function can actually change the caller's account/mutate
the list, and so a whole `Account` struct isn't copied on every call), while `double amount` is
**by value** (a copy - the function has no business modifying whatever variable the caller passed
in for the amount).

---

## Week 4 (skipping the "teacher + student small project" - this whole semester project plays
that role)

---

## Week 5 - Arrays, structures, recursion

### Lecture 25/26 - Arrays, indexing and accessing elements
`std::vector<Account>` and `std::vector<Transaction>` (used everywhere, first created in
`main.cpp`/`MainWindow.cpp`) are C++'s dynamically-sized array - the direct successor to the
fixed-size arrays this lecture introduces. Indexing is used constantly: `accounts[idx]`,
`transactions[i]`. A genuine fixed-size C-style array also appears in
`Utils::generateSalt` (`utils.cpp`): `static const char hexChars[] = "0123456789abcdef";`,
indexed with `hexChars[dist(gen)]` to build a random salt.

### Lecture 27 - Searching & sorting
- **Searching:** `Utils::findAccountIndex` (`utils.cpp`) is a binary search (see Lecture 29/30 -
  it's written recursively).
- **Sorting:** `SmartSave::computeSpendingByCategory` (`smartsave.cpp`) finishes by sorting the
  category breakdown biggest-first with a hand-written **selection sort** - repeatedly scanning
  the unsorted remainder for the largest total and swapping it into place - rather than reaching
  for `std::sort`, so the algorithm itself is visible and explainable.

### Lecture 28 - Structures and enums
`Account` and `Transaction` (`account.h`, `transaction.h`) are the two core `struct`s. Three
`enum class`es model fixed sets of states: `AccountType` (SAVINGS/CURRENT), `AccountStatus`
(ACTIVE/BLOCKED/CLOSED), `TransactionType` (DEPOSIT/WITHDRAWAL/TRANSFER_IN/TRANSFER_OUT).
`BankService` adds several more small structs for return values (`Result`, `LoginResult`,
`EndOfDaySummary`, `CategoryTotal`) instead of returning several loose values.

### Lecture 29/30 - Recursion
`Utils::findAccountIndex` (`utils.cpp`) calls a recursive helper,
`binarySearchAccounts(accounts, target, low, high)`:
- **Base cases:** `low > high` (not found), or `accounts[mid].accountNumber == target` (found).
- **Recursive cases:** search the right half (`mid + 1, high`) or the left half
  (`low, mid - 1`) depending on the comparison.

This works because accounts are always kept sorted ascending by account number (new accounts
always get the next-highest number - see `Utils::nextAccountNumber`), so it's a real,
justified use of recursion, not recursion for its own sake - and it turns every account lookup
from O(n) to O(log n).

---

## Week 6

### Lecture 31 - Passing arrays to functions
Nearly every function in `bankservice.cpp`, `admin.cpp`, and `atm.cpp` takes
`std::vector<Account>&` and/or `std::vector<Transaction>&` as parameters - passing the whole
"array" of records into a function by reference, the modern equivalent of passing a C array
together with its length, but safer (the vector always knows its own size) and able to mutate
the caller's data directly when declared as a reference.

### Lecture 32/33 - Multidimensional arrays, matrix algebra using 2-D arrays
`BankService::EndOfDaySummary` (`bankservice.h`) has a real fixed-size 2-D array:
```cpp
double byTypeMatrix[2][2] = {{0.0, 0.0}, {0.0, 0.0}};
// row = account type (0 = SAVINGS, 1 = CURRENT), column = 0 (money in) / 1 (money out)
```
`BankService::computeEndOfDaySummary` (`bankservice.cpp`) fills it in with
`summary.byTypeMatrix[row][col] += t.amount;` for every transaction made today - a small
matrix-accumulation, the introductory form of "matrix algebra" this lecture covers. It's
displayed as a small table in both the console (`Admin::endOfDaySummary` in `admin.cpp`) and the
GUI (`AdminDashboardPage::onEndOfDaySummary` in `gui/AdminDashboardPage.cpp`).

### Lecture 34 - Character arrays and strings
`std::string` is used throughout as the safe, modern replacement for raw character arrays -
every `Account`/`Transaction` text field. Character-level string processing (the actual skill
this lecture teaches) shows up in `FileHandler::escapeField`/`unescapeField`/`splitEscaped`
(`fileHandler.cpp`), which walk a string one `char` at a time (`for (char c : raw)`) to
escape/unescape the `|` delimiter, and in `Utils::hashPin` (`utils.cpp`), which does the same to
turn a PIN into a hash.

### Lecture 35 - Built-in character-handling library
`<cctype>` functions are used throughout `validation.cpp` and `utils.cpp`: `std::isdigit`
(PIN/amount/account-number validation), `std::isalpha` (name validation), `std::isspace`
(`Utils::trim`), and `std::tolower`/`std::toupper` (case-insensitive account-type matching in
`Validation::isValidAccountType` and `Admin::openAccount`).

---

## Beyond the lesson plan: structs -> classes, and the GUI

The brief also asks for "structures or classes" and "basic object-oriented design." The console
app deliberately stays at the struct-plus-free-functions level the course teaches first
(`Account`/`Transaction` as plain data, `BankService`/`Validation`/`Utils` as namespaces of
functions that operate on them) - straightforward to read and explain line by line.

The Qt GUI (`gui/`, a bonus feature straight off the course brief's own bonus list) is where this
project also demonstrates full class-based OOP on top of that same foundation: `MainWindow`,
`AtmDashboardPage`, `AdminDashboardPage`, `HomePage`, `AtmLoginPage`, and every dialog in
`gui/dialogs/` are C++ classes with private member data, public methods, constructors, and
Qt's signal/slot mechanism connecting them - inheriting from `QWidget`/`QDialog` and building on
top of the exact same `BankService` functions the console app calls, so the two front ends never
duplicate a single business rule.
