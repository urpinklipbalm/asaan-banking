# Asaan Bank

A console-based Banking System + ATM Simulation, built for the FOCP (Fundamentals of
Programming in C++) group project. Two screens - an **Admin panel** for bank staff and an
**ATM** for customers - share the same account records through file handling, so a change made
on one side is immediately visible on the other.

Built by **Asma Imran** and **Adeena Reham**. See [STATUS.md](STATUS.md) for exactly what's
done and what's left to build.

## Quick start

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

## Demo accounts

| Account No. | Holder       | Type    | PIN  | Balance      | Notes                          |
|-------------|--------------|---------|------|--------------|---------------------------------|
| 100000      | Asma Imran   | Savings | 1234 | Rs. 17,000   | Has a "Laptop Fund" savings goal (Rs. 5,000 / Rs. 150,000 saved so far) |
| 100001      | Adeena Reham | Current | 5678 | Rs. 27,000   | Received a transfer from 100000 |
| 100002      | Ahmed Chaudhry | Savings | 4321 | Rs. 10,000   |                                |
| 100003      | Emaan Khurram  | Current | 1122 | Rs. 50,000   |                                |

Log into the ATM with any of these to see deposits, a withdrawal, a transfer, and a SmartSave
goal already in the transaction history.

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
- [ ] Transaction search/filter by category and date - **TODO(Adeena)**, see STATUS.md
- [ ] Admin review workflow for locked accounts - **TODO(Adeena)**, see STATUS.md
- [ ] Receipt file generation - **TODO(Adeena)**, see STATUS.md

## Project structure

```
asaanbank/
  main.cpp          entry point, startup + top-level menu
  account.h/.cpp     Account struct
  transaction.h/.cpp Transaction struct
  utils.h/.cpp        dates, id counters, PIN hashing, shared constants
  validation.h/.cpp   input and business-rule checks
  ui.h/.cpp           console UI toolkit (colors, tables, masked input, progress bar)
  fileHandler.h/.cpp  accounts.txt / transactions.txt read & write
  atm.h/.cpp          ATM module
  smartsave.h/.cpp    SmartSave module
  admin.h/.cpp        Admin module
  receipts.h/.cpp     receipt file generation (bonus, TODO)
  Makefile
  accounts.txt / transactions.txt   seeded demo data
docs/
  Asaan_Bank_Proposal.pdf   our submitted proposal
  Class_Activity_Brief.pdf  the course brief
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

Asma built the full working system (~75%) so it's demoable end-to-end; Adeena's remaining ~25%
is three self-contained bonus features, already wired into the menus as clearly-marked stubs.
Full details, including exactly what to implement and how to verify it, are in
[STATUS.md](STATUS.md).

*Note: this differs from the division table in our submitted proposal (which split by whole
module - Asma=ATM, Adeena=Admin). We should update that table before final submission to match
what actually happened.*
