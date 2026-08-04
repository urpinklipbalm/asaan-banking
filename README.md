# Asaan Bank

A console-based Banking System + ATM Simulation, built for the FOCP (Fundamentals of
Programming in C++) group project. Two screens - an **Admin panel** for bank staff and an
**ATM** for customers - share the same account records through file handling, so a change made
on one side is immediately visible on the other.

Built by **Asma Imran** and **Adeena Reham**. See [STATUS.md](STATUS.md) for exactly what's
done and what's left to build, and [FOCP_CONCEPTS.md](FOCP_CONCEPTS.md) for how every topic from
the course's lesson plan shows up somewhere in this code (useful for viva prep).

There are **two front ends over the exact same account data and business logic**: the required
console app, and a bonus Qt desktop GUI (the "GUI version" bonus item from the course brief).
Both read/write the same `accounts.txt`/`transactions.txt`, so an action taken in one is
immediately visible in the other.

## Quick start - console app (required)

```bash
cd asaanbank
make run
```

On Windows (MinGW), if you don't have `make`:
```bash
g++ -std=c++17 *.cpp -o asaanbank.exe
asaanbank.exe
```

The app reads/writes `accounts.txt` and `transactions.txt` in the `asaanbank/` folder. A small
demo dataset is already seeded there - see **Demo accounts** below.

## Quick start - desktop GUI (bonus)

Requires Qt 6 (`brew install qt` on macOS) and CMake.

```bash
cd asaanbank/gui
mkdir -p build && cd build
cmake .. -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
cmake --build . -j 4
cd ../..
./asaanbank_gui
```

The GUI binary is built straight into `asaanbank/` so it reads/writes the same data files as the
console app. It's a clean, card-based interface (home screen -> ATM login/dashboard or Admin
dashboard) with dialogs for every action, an animated tick confirmation on successful deposits/
withdrawals/transfers, and the same business rules underneath (see **Architecture** below - the
GUI calls the exact same `BankService::*` functions the console app does, so nothing is
duplicated or can drift out of sync).

## Demo accounts

| Account No. | Holder       | Type    | PIN  | Notes                          |
|-------------|--------------|---------|------|---------------------------------|
| 100000      | Asma Imran   | Savings | 1234 | Has a "Laptop Fund" savings goal; the main account used for day-to-day GUI testing |
| 100001      | Adeena Reham | Current | 5678 | Receives a transfer from 100000 |
| 100002      | Ahmed Chaudhry | Savings | 4321 |                                |
| 100003      | Emaan Khurram  | Current | 1122 |                                |
| 100004      | Sohaib Amir  | Savings | 1212 | Added later while testing transfers/GUI polish - not part of the original proposal's 4-account set, kept because it exercises the "who sent it" transfer display between 100000 and 100004 |

Log into the ATM with any of these to see deposits, withdrawals, transfers, and a SmartSave goal
in the transaction history. Balances aren't listed here on purpose - both `accounts.txt` and
`transactions.txt` get rewritten by real use (yours, Adeena's, anyone's), so any fixed number
would go stale after the first login. Treat the data files as a living demo dataset, not a fixed
fixture.

## Feature checklist

Checked against the group project brief and our own proposal.

### Admin panel (required)
- [x] Open new account (auto-generated unique account number)
- [x] View one account's full details
- [x] View the full list of accounts
- [x] Edit customer/account details
- [x] Block / reactivate / close an account
- [x] Reset a customer's PIN and clear a lockout
- [x] View transaction history (single account and bank-wide)
- [x] End-of-day summary (today's deposits, withdrawals, active account count)

### ATM (required)
- [x] Login with account number + PIN, lockout after 3 wrong tries
- [x] Check balance
- [x] Deposit cash
- [x] Withdraw cash (checked against balance and daily withdrawal limit)
- [x] Transfer to another account (destination must exist and be active)
- [x] Mini statement of recent transactions
- [x] Change PIN

### Business rules
- [x] Unique, auto-generated account numbers and transaction IDs (persist correctly across restarts)
- [x] Numeric, fixed-length PIN; locked after 3 wrong tries until an admin resets it
- [x] Every amount validated (numeric, > 0) before it's accepted anywhere
- [x] Withdrawals refused past balance or the daily withdrawal limit
- [x] Blocked/closed accounts can't deposit, withdraw, or transfer
- [x] Transfers debit one side and credit the other together, logged as two linked transactions
- [x] Every successful action is saved to file immediately (not just on exit)
- [x] PINs are hashed (salted), never stored as plain text

### SmartSave (our added feature)
- [x] Optional category tag on deposit/withdrawal (blank -> "general")
- [x] One savings goal at a time; deposits tagged "savings" count toward it
- [x] "My Spending" report: category breakdown + goal progress bar
- [x] "Large withdrawal, are you sure?" confirmation

### Bonus features
- [x] Automatic account locking after repeated wrong PIN attempts (required lockout, already above)
- [x] **GUI version** - full Qt desktop app, see "Quick start - desktop GUI" above
- [x] Transaction search/filter by category and date (console: Admin menu; GUI: Admin dashboard's "Search / Filter" tile)
- [x] Admin review workflow for locked accounts (console: Admin menu; GUI: Admin dashboard's "Locked Accounts" tile)
- [x] Receipt file generation - `receipt_<transactionId>.txt` written after every deposit/withdraw/transfer, from either front end

### A few extra FOCP concepts we made sure to genuinely use
Not required by the proposal, but the course covers them and we wanted real (not contrived)
examples of each - see [FOCP_CONCEPTS.md](FOCP_CONCEPTS.md) for the full lesson-by-lesson map:
- [x] **Recursion** - `Utils::findAccountIndex` is a recursive binary search (`utils.cpp`)
- [x] **A manual sorting algorithm** - `SmartSave::computeSpendingByCategory` selection-sorts the
  category breakdown, biggest spender first (`smartsave.cpp`)
- [x] **A 2-D array / matrix** - the end-of-day summary breaks today's activity down by account
  type in a real `double[2][2]` matrix (`bankservice.h`/`.cpp`)

## Project structure

```
asaanbank/
  main.cpp          entry point, startup + top-level menu
  account.h/.cpp     Account struct
  transaction.h/.cpp Transaction struct
  utils.h/.cpp        dates, id counters, PIN hashing, shared constants, recursive account search
  validation.h/.cpp   input and business-rule checks
  ui.h/.cpp           console UI toolkit (colors, tables, masked input, progress bar)
  fileHandler.h/.cpp  accounts.txt / transactions.txt read & write
  bankservice.h/.cpp  all business logic (validation + persistence), shared by console AND gui
  atm.h/.cpp          ATM console screen (input/output only - calls BankService)
  smartsave.h/.cpp    SmartSave data logic (category totals, goal tracking)
  admin.h/.cpp        Admin console screen (input/output only - calls BankService)
  receipts.h/.cpp     receipt file generation (bonus)
  Makefile
  accounts.txt / transactions.txt   seeded demo data
  gui/                Qt desktop GUI (bonus) - see below
docs/
  Asaan_Bank_Proposal.pdf   our submitted proposal
  Class_Activity_Brief.pdf  the course brief
```

### `gui/` structure
```
gui/
  main.cpp                  QApplication entry point, applies the app-wide stylesheet
  MainWindow.h/.cpp          owns the shared data + a QStackedWidget of pages
  theme.h                    color palette, QSS stylesheet, drop-shadow helper
  HomePage.h/.cpp             landing screen (ATM / Admin choice)
  AtmLoginPage.h/.cpp         account number + PIN login card
  AtmDashboardPage.h/.cpp     balance card, quick-action buttons, weekly spend chart,
                              top categories, recent transactions, all ATM actions
  AdminDashboardPage.h/.cpp   stat cards, accounts table + all Admin actions
  BalanceCard.h/.cpp          the custom-painted "credit card" balance panel
  BarChart.h/.cpp             small reusable hand-painted bar chart (no charting lib)
  StatCard.h/.cpp             small reusable colored "headline number" panel
  IconTile.h/.cpp             the colored circular action-tile icon buttons
  Categories.h                the shared category list used by every category dropdown
  SuccessToast.h/.cpp         the animated tick-confirmation popup
  dialogs/                    one small QDialog per form (deposit, transfer, open account, ...)
  CMakeLists.txt              builds against the same backend .cpp files as the console app
```

## Data files

`accounts.txt` and `transactions.txt` are plain text, one record per line, fields separated by
`|` (backslash-escaped so names/addresses can contain spaces or commas). `accounts.txt` is
rewritten in full after every change; `transactions.txt` is append-only. Both are read once at
startup and written immediately after every successful action, so the Admin and ATM screens
never drift out of sync within a session.

PINs are never stored as plain text - each account stores a random salt plus a salted hash of
the PIN (see `Utils::hashPin` in `utils.cpp`). It's a simple, dependency-free hash appropriate
for course scope, not meant as production-grade cryptography.

## Division of work

Asma built the full working system end-to-end - the required console app, SmartSave, the three
bonus items (search/filter, locked-account review, receipts) that were originally scoped to
Adeena, and the entire bonus Qt GUI, including a full visual pass after the first working version
(replacing gradients with solid colors, a real dashboard with a weekly spend chart + category
breakdown + recent-transactions list showing who a transfer went to/came from, category dropdowns
instead of free-text, and a scroll-area fix for the dashboard overflowing on smaller windows).
See [STATUS.md](STATUS.md) for the full history of what was built when.

Adeena hasn't picked up a piece of this yet. Whatever she adds after pulling is hers to scope -
this doc doesn't guess at it on her behalf.

*Note: this differs from the division table in our submitted proposal (which split by whole
module - Asma=ATM, Adeena=Admin). We should update that table before final submission to match
what actually happened.*
