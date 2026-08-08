# Asaan Bank

**A console-based Banking System + ATM Simulation — with a bonus Qt desktop GUI over the same backend.**

_Fundamentals of Programming in C++ (FOCP) | Group Project | Asma Imran & Adeena Reeham_

---

## 1. Overview

Asaan Bank simulates a real banking system with two independent front ends that operate on the
exact same underlying data: an **Admin panel** for bank staff, and an **ATM screen** for
customers. Both read and write the same account and transaction records through file handling,
so a change made on one side — a deposit at the ATM, an account block from the Admin panel — is
immediately visible on the other the next time it's accessed. There is no separate database and
no server; persistence is handled entirely through `accounts.txt` and `transactions.txt`, written
to disk after every successful action.

The required part of the brief (account management, deposits, withdrawals, transfers, PIN
security, file persistence) is treated as non-negotiable — it has to work correctly end-to-end
before anything else is layered on top. On top of that required core, the project adds one
original feature (**SmartSave**, described below) and several of the bonus items from the course
brief, including a full **Qt6 desktop GUI** that calls the exact same business-logic functions as
the console app, so the two front ends can never drift out of sync with each other.

See [STATUS.md](STATUS.md) for a granular build log of what was done and when, and
[FOCP_CONCEPTS.md](FOCP_CONCEPTS.md) for a lesson-by-lesson map of where each FOCP course topic
shows up in the code

## 2. Why "Asaan Bank"?

"Asaan" (آسان) is Urdu for "easy" or "simple." The name reflects the actual design goal: a bank
account that's simple enough that you can see _where your money went_, not just a balance number
that goes up and down with no context attached. That idea is what SmartSave is built around —
rather than treating every transaction as a fire-and-forget log entry, the system lets a customer
tag what a transaction was for and track progress toward something they're saving up for, using
nothing beyond what the course already teaches: structs, vectors, loops, and file I/O.

## 3. Quick Start

### Console app (required)

```bash
cd asaanbank
make run
```

On Windows (MinGW), if `make` isn't available:

```bash
g++ -std=c++17 *.cpp -o asaanbank.exe
asaanbank.exe
```

The app reads and writes `accounts.txt` and `transactions.txt` inside the `asaanbank/` folder. A
small seeded demo dataset is already there — see **Demo accounts** below.

### Desktop GUI (bonus)

Requires **Qt 6** (`brew install qt` on macOS) and **CMake**.

```bash
cd asaanbank/gui
mkdir -p build && cd build
cmake .. -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
cmake --build . -j 4
cd ../..
./asaanbank_gui
```

The GUI binary is built straight into `asaanbank/`, so it reads and writes the _same_ data files
as the console app — running one after the other on the same machine shows the same accounts and
transaction history in both. It's a card-based interface (home screen → ATM login/dashboard or
Admin dashboard) with a dedicated dialog for every action, an animated tick confirmation on
successful deposits/withdrawals/transfers, and the same business rules underneath, because the
GUI calls the exact same `BankService::*` functions the console app does (see **Architecture**
below) — nothing is duplicated, so nothing can drift out of sync.

## 4. Demo Accounts

| Account No. | Holder         | Type    | PIN  | Notes                                                                                                                   |
| ----------- | -------------- | ------- | ---- | ----------------------------------------------------------------------------------------------------------------------- |
| 100000      | Asma Imran     | Savings | 1234 | Has a "Laptop Fund" savings goal; main account used for GUI testing                                                     |
| 100001      | Adeena Reham   | Current | 5678 | Receives a transfer from 100000                                                                                         |
| 100002      | Ahmed Chaudhry | Savings | 4321 |                                                                                                                         |
| 100003      | Emaan Khurram  | Current | 1122 |                                                                                                                         |
| 100004      | Sohaib Amir    | Savings | 1212 | Added later while testing transfers/GUI polish — exercises the "who sent it" transfer display between 100000 and 100004 |

Log into the ATM with any of these to see deposits, withdrawals, transfers, and a SmartSave goal
already present in the transaction history. Balances are intentionally not listed here —
`accounts.txt` and `transactions.txt` get rewritten by real use (by either of us, or anyone
running the app), so a fixed number printed in this table would go stale the first time someone
logs in. Treat the seeded data as a living demo dataset, not a fixed fixture.

## 5. Feature Checklist

Checked against the group project brief and our own proposal.

### Admin panel (required)

- [x] Open new account (auto-generated, uniqueness-checked account number)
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

- [x] Optional category tag on deposit/withdrawal (blank → "general")
- [x] One savings goal at a time; deposits tagged "savings" count toward it
- [x] "My Spending" report: category breakdown + goal progress bar
- [x] "Large withdrawal, are you sure?" confirmation

### Bonus features

- [x] Automatic account locking after repeated wrong PIN attempts (required lockout, listed above)
- [x] **GUI version** — full Qt desktop app, see **Quick Start** above
- [x] Transaction search/filter by category and date (console: Admin menu; GUI: Admin dashboard's "Search / Filter" tile)
- [x] Admin review workflow for locked accounts (console: Admin menu; GUI: Admin dashboard's "Locked Accounts" tile)
- [x] Receipt file generation — `receipt_<transactionId>.txt` written after every deposit/withdraw/transfer, from either front end

### A few extra FOCP concepts we made sure to genuinely use

Not required by the proposal, but the course covers them and we wanted real (not contrived)
examples of each — see [FOCP_CONCEPTS.md](FOCP_CONCEPTS.md) for the full lesson-by-lesson map:

- [x] **Recursion** — `Utils::findAccountIndex` is a recursive binary search (`utils.cpp`)
- [x] **A manual sorting algorithm** — `SmartSave::computeSpendingByCategory` selection-sorts the category breakdown, biggest spender first (`smartsave.cpp`)
- [x] **A 2-D array / matrix** — the end-of-day summary breaks today's activity down by account type in a real `double[2][2]` matrix (`bankservice.h`/`.cpp`)

## 6. Architecture

The console app and the GUI are two thin front ends over one shared backend:

```
Console (atm.cpp / admin.cpp)  ─┐
                                 ├──►  BankService  ──►  FileHandler  ──►  accounts.txt / transactions.txt
Qt GUI (gui/*Page.cpp)         ─┘
```

- **`BankService`** holds all business logic — validation, PIN checks, lockouts, balance math,
  transfers, SmartSave calculations. Every rule in the **Business rules** section above lives
  here exactly once.
- **`FileHandler`** is the only code that touches disk. It owns the read/parse and
  serialize/write logic for both data files.
- **The console screens (`atm.cpp`, `admin.cpp`)** and **the GUI pages** are purely
  input/output — they collect user input, call into `BankService`, and render the result. Neither
  front end contains its own copy of a business rule, which is what guarantees the console and
  GUI can never disagree about, say, whether a withdrawal should be allowed.

## 7. Project Structure

```
asaanbank/
  main.cpp             entry point, startup + top-level menu
  account.h/.cpp        Account struct
  transaction.h/.cpp    Transaction struct
  utils.h/.cpp           dates, id counters, PIN hashing, shared constants, recursive account search
  validation.h/.cpp      input and business-rule checks
  ui.h/.cpp               console UI toolkit (colors, tables, masked input, progress bar)
  fileHandler.h/.cpp      accounts.txt / transactions.txt read & write
  bankservice.h/.cpp      all business logic (validation + persistence), shared by console AND GUI
  atm.h/.cpp               ATM console screen (input/output only — calls BankService)
  smartsave.h/.cpp         SmartSave data logic (category totals, goal tracking)
  admin.h/.cpp             Admin console screen (input/output only — calls BankService)
  receipts.h/.cpp          receipt file generation (bonus)
  Makefile
  accounts.txt / transactions.txt   seeded demo data
  gui/                     Qt desktop GUI (bonus) — see below
docs/
  Asaan_Bank_Proposal.pdf   our submitted proposal
  Class_Activity_Brief.pdf  the course brief
```

### `gui/` structure

```
gui/
  main.cpp                   QApplication entry point, applies the app-wide stylesheet
  MainWindow.h/.cpp           owns the shared data + a QStackedWidget of pages
  theme.h                     color palette, QSS stylesheet, drop-shadow helper
  HomePage.h/.cpp              landing screen (ATM / Admin choice)
  AtmLoginPage.h/.cpp          account number + PIN login card
  AtmDashboardPage.h/.cpp      balance card, quick-action buttons, weekly spend chart,
                               top categories, recent transactions, all ATM actions
  AdminDashboardPage.h/.cpp    stat cards, accounts table + all Admin actions
  BalanceCard.h/.cpp           the custom-painted "credit card" balance panel
  BarChart.h/.cpp              small reusable hand-painted bar chart (no charting library)
  StatCard.h/.cpp              small reusable colored "headline number" panel
  IconTile.h/.cpp              the colored circular action-tile icon buttons
  Categories.h                 shared category list used by every category dropdown
  SuccessToast.h/.cpp          the animated tick-confirmation popup
  dialogs/                     one small QDialog per form (deposit, transfer, open account, ...)
  CMakeLists.txt               builds against the same backend .cpp files as the console app
```

## 8. Data Files

`accounts.txt` and `transactions.txt` are plain text, one record per line, fields separated by
`|` (backslash-escaped so names/addresses can contain spaces or commas).

- **`accounts.txt`** — rewritten in full after every change to any account.
- **`transactions.txt`** — append-only; a new line is added for every successful action and
  existing lines are never touched.

Both files are read once at startup and written immediately after every successful action, so the
Admin and ATM screens never drift out of sync within a session, and nothing is lost if the program
crashes or a terminal is closed mid-session.

### Account record

Account number, holder name, contact details, account type, PIN (hashed, never stored as plain
text), balance, status (active/blocked/closed), a counter for failed PIN attempts, today's
withdrawal total, and — for SmartSave — an optional goal name, goal amount, and amount saved
toward it so far.

### Transaction record

Transaction ID, account number, type (deposit, withdrawal, transfer-in, transfer-out), amount, a
category tag (defaults to `"general"` if none is set), date and time, and the balance left after
the transaction.

### PIN security

PINs are never stored as plain text — each account stores a random salt plus a salted hash of the
PIN (`Utils::hashPin` in `utils.cpp`). This is a simple, dependency-free hash appropriate for
course scope, not intended as production-grade cryptography.

## 9. Division of Work

The project work was divided between **Asma Imran** and **Adeena Reham** so that both members
contributed to the core banking system, business logic, file handling, additional features, and
the Qt GUI. The division was kept balanced according to both the amount of work and the
difficulty of implementation.

### Asma Imran

**ATM & customer-side functionality**

- ATM login using account number and PIN
- Failed PIN attempt handling and automatic account lockout
- Balance enquiry
- Cash deposit functionality
- Cash withdrawal functionality
- Daily withdrawal-limit checking
- Account-to-account transfers
- Mini statement / recent transaction display
- Customer PIN change functionality

**SmartSave features**

- Transaction category tagging
- Savings goal creation and tracking
- "My Spending" category breakdown
- Savings goal progress calculation and display
- Large-withdrawal confirmation feature
- Manual selection-sort implementation for spending categories

**Qt GUI — ATM side**

- ATM login page
- ATM dashboard
- Balance-card interface
- Deposit, withdrawal, transfer, PIN change, and SmartSave dialogs
- Recent-transactions display
- Weekly spending and category visualizations
- ATM-side GUI integration with `BankService`
- Success confirmation / transaction feedback in the GUI

**Supporting work**

- ATM-related testing and debugging
- Testing transfers and transaction histories
- Integration of ATM features with shared account and transaction files
- Contributions to project documentation and viva preparation

### Adeena Reham

**Admin & account management**

- New account creation
- Automatic unique account-number generation
- Viewing individual account details
- Viewing the complete account list
- Editing customer/account information
- Blocking and reactivating accounts
- Closing accounts
- Admin PIN reset and account-unlock functionality
- Viewing account-specific and bank-wide transaction history
- End-of-day banking summary

**Core backend & data management**

- `Account` and `Transaction` data structures
- Reading and writing `accounts.txt`
- Reading and writing `transactions.txt`
- Immediate persistence of successful transactions
- Input and business-rule validation
- Account status validation
- Transaction and account ID management
- PIN hashing and salted PIN storage
- Recursive account-search implementation
- End-of-day 2-D array/matrix calculations

**Bonus & administrative features**

- Transaction search and filtering by category/date
- Locked-account review workflow
- Receipt file generation
- Admin-side transaction management and reporting

**Qt GUI — Admin side**

- Admin dashboard
- Account statistics/cards
- Accounts table
- Open/edit/view account dialogs
- Block, reactivate, close, and PIN-reset actions
- Transaction search/filter interface
- Locked-account management interface
- Admin-side GUI integration with `BankService`

**Supporting work**

- Admin and backend testing/debugging
- File-handling and persistence testing
- Validation and edge-case testing
- Contributions to project documentation and viva preparation

### Shared responsibilities

Both members worked together on:

- Overall system design and architecture
- Deciding account and transaction file formats
- Integration of the console application with the shared `BankService`
- Integration of the Qt GUI with the same backend
- Transfer and cross-account testing
- Integration testing between the Admin and ATM systems
- Edge-case and invalid-input testing
- Testing consistency between console and GUI versions
- Final GUI polishing
- README and project documentation
- Final project testing
