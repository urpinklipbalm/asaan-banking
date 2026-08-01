# STATUS - what's done, what's left (read this first, Adeena!)

This is the handoff doc. It's kept up to date with the code as it's built, so if something here
ever disagrees with what you see in the source, trust the source and ping Asma.

## 1. Project status at a glance

**The core system is fully working end-to-end.** You can clone this repo, run `make run` in
`asaanbank/`, and use every required Admin and ATM feature plus SmartSave right now - nothing
required is stubbed or missing.

| Feature | Status |
|---|---|
| Admin: open/view/edit/block-reactivate-close accounts | Done |
| Admin: reset PIN / clear lockout | Done |
| Admin: transaction history (single account + bank-wide) | Done |
| Admin: end-of-day summary | Done |
| ATM: login + lockout after 3 wrong PINs | Done |
| ATM: check balance, deposit, withdraw, transfer, mini statement, change PIN | Done |
| Business rules (unique IDs, PIN hashing, amount validation, daily limit, blocked/closed checks, linked transfer legs, immediate persistence) | Done |
| SmartSave: category tagging, savings goal, spending report, large-withdrawal confirm | Done |
| Bonus: automatic lockout (the required lockout rule itself) | Done |
| Bonus: transaction search/filter by category & date | **TODO(Adeena)** - item 1 below |
| Bonus: admin review workflow for locked accounts | **TODO(Adeena)** - item 2 below |
| Bonus: receipt file generation | **TODO(Adeena)** - item 3 below |

## 2. What's fully implemented

- **`account.h`/`.cpp`, `transaction.h`/`.cpp`** - the two core data structs (`Account`,
  `Transaction`) plus enum-to-string helpers used everywhere else.
- **`utils.h`/`.cpp`** - current date/time, unique account number & transaction ID generation
  (derived from the max ID already on file, so it stays correct across restarts), the salted PIN
  hashing functions, string trimming, and the shared business-rule constants (`PIN_LENGTH`,
  `MAX_PIN_ATTEMPTS`, `DAILY_WITHDRAWAL_LIMIT`, `LARGE_WITHDRAWAL_PERCENT`).
- **`validation.h`/`.cpp`** - name/phone/PIN/amount/account-type/date validation, shared by both
  Admin and ATM.
- **`ui.h`/`.cpp`** - everything on screen: the banner, colored success/error/warning/info
  messages, numbered menus, validated menu-choice/amount/line input, masked PIN entry (asterisks,
  cross-platform), currency formatting, the SmartSave progress bar, and the account/transaction
  tables.
- **`fileHandler.h`/`.cpp`** - reads/writes `accounts.txt` and `transactions.txt` (pipe-delimited,
  backslash-escaped so free-text fields can contain spaces/commas). `accounts.txt` is rewritten
  after every change; `transactions.txt` is append-only. Malformed lines are skipped with a
  warning instead of crashing.
- **`atm.h`/`.cpp`** - the whole ATM module: login with lockout, deposit, withdraw (daily limit +
  large-withdrawal confirmation), transfer (as two linked transaction records), mini statement,
  change PIN, and the SmartSave menu hooks.
- **`smartsave.h`/`.cpp`** - category prompting, goal setting/tracking, the category-spending
  breakdown, and the large-withdrawal check.
- **`admin.h`/`.cpp`** - account open/view/edit/status-change, PIN reset + lockout clear,
  per-account and bank-wide transaction history, and the end-of-day summary. (Also contains the
  three TODO stubs described below.)
- **`main.cpp`** - startup sequence (create data files if missing -> load both -> initialize ID
  counters -> top-level Admin/ATM/Exit menu).
- **`accounts.txt` / `transactions.txt`** - seeded with four demo accounts and a handful of
  transactions so the app is immediately demoable (see README's "Demo accounts" table).

## 3. What's left for you (Adeena) - three self-contained items

Each of these already has a working function signature, is already wired into the Admin menu,
compiles today, and just prints a "coming soon" message. None of them require touching any other
file. Do them in whatever order you like - they don't depend on each other.

### Item 1 - Transaction search/filter (`Admin::searchFilterTransactions` in `admin.cpp`)
**What it needs to do:** let the admin filter the transaction list by category (exact or partial
text match) and/or a date range, then display the results.
**Already built for you to call:**
- `Validation::isValidDateString(const std::string&)` in `validation.h` - checks a `"YYYY-MM-DD"`
  string is well-formed.
- `UI::printTransactionsTable(const std::vector<Transaction>&)` in `ui.h` - prints a formatted
  table, exactly what `Admin::viewBankWideHistory` already uses.
- `Transaction::category` and `Transaction::timestamp` (first 10 characters of `timestamp` are
  the date) are the two fields you're filtering on.
**Sketch:**
```cpp
// prompt for an optional category and an optional "YYYY-MM-DD" from/to date
// (blank = don't filter on that field)
// walk `transactions`, keep entries matching what was entered
// UI::printTransactionsTable(matches);
```
**How to verify:** run the app, log a few transactions with different categories/dates (or just
use the seeded demo data), then confirm the filtered list only contains matching rows.

### Item 2 - Review locked accounts (`Admin::reviewLockedAccounts` in `admin.cpp`)
**What it needs to do:** list every account that's currently locked out
(`failedPinAttempts >= MAX_PIN_ATTEMPTS`), let the admin pick one, and unlock it.
**Already built for you to call:**
- `MAX_PIN_ATTEMPTS` constant in `utils.h`.
- `UI::printAccountsTable(const std::vector<Account>&)` in `ui.h`.
- The existing PIN-reset logic in `resetPinAndClearLockout()` just above it in `admin.cpp` - don't
  duplicate that logic, just call it (or copy its unlock lines: set a new PIN, or just clear
  `failedPinAttempts` to 0 and `FileHandler::saveAllAccounts(accounts)` if you don't want to force
  a new PIN).
**Sketch:**
```cpp
// build a vector of accounts where failedPinAttempts >= MAX_PIN_ATTEMPTS
// UI::printAccountsTable(locked);
// if any exist, ask which account number to unlock, then clear its lockout
```
**How to verify:** from the ATM, enter the wrong PIN 3 times on any demo account to lock it, then
confirm it shows up here and can be unlocked.

### Item 3 - Receipt file generation (`Receipts::writeReceipt` in `receipts.cpp`)
**What it needs to do:** write a short, readable text receipt after every successful ATM
transaction, to its own file `receipt_<transactionId>.txt` in the `asaanbank/` folder.
**Already wired in:** every call site (deposit, withdraw, both legs of a transfer in `atm.cpp`)
already calls `Receipts::writeReceipt(t, acc)` - you're only filling in the function body in
`receipts.cpp`.
**What to include:** bank name, transaction ID, account number (feel free to mask part of it,
e.g. show only the last 3 digits), transaction type, amount, category, timestamp, and resulting
balance. **Never** write the PIN or PIN hash to a receipt.
**Sketch:**
```cpp
void Receipts::writeReceipt(const Transaction& t, const Account& acc) {
    std::ofstream file("receipt_" + std::to_string(t.transactionId) + ".txt");
    file << "ASAAN BANK - Transaction Receipt\n";
    // ...transaction id, account, type, amount, category, timestamp, resulting balance
}
```
**How to verify:** do any ATM deposit/withdraw/transfer and confirm a matching `receipt_*.txt`
file appears in `asaanbank/` with sensible contents (and check it's in `.gitignore` - it already
is, since receipts are runtime output, not source).

## 4. How to build and run

```bash
cd asaanbank
make run          # builds and runs in one step
# or separately:
make               # builds ./asaanbank
./asaanbank
make clean         # removes build output
```

Windows/MinGW, no `make` needed:
```bash
g++ -std=c++17 *.cpp -o asaanbank.exe
asaanbank.exe
```

Git identity - before committing, set your own name/email locally (don't use Asma's):
```bash
git config user.name "Adeena Reham"
git config user.email "your-email@example.com"
```
You'll also need to already be added as a collaborator on the GitHub repo for `git push` to work.

## 5. Open questions / decisions to confirm together

- The proposal's Section 10 division-of-work table (Asma=ATM, Adeena=Admin) no longer matches
  reality (Asma built the full working core; Adeena owns the three bonus items above). Worth
  updating before final submission so the report matches what we actually did.
- PIN length is fixed at 4 digits (`PIN_LENGTH` in `utils.h`) - fine to change if we want, just
  a constant.
- Daily withdrawal limit is currently Rs. 50,000 and the "large withdrawal" confirmation
  threshold is 50% of balance (both constants in `utils.h`) - adjust if these feel off for the
  demo.

## 6. Suggested order of work

1. Item 2 (review locked accounts) - smallest, reuses the most existing code.
2. Item 3 (receipts) - straightforward file-writing, easy to demo.
3. Item 1 (search/filter) - a bit more logic (parsing an optional date range), do it last.

After each one, re-run the manual test flow: create/reuse a demo account, trigger the feature
from its menu, and confirm the output/file looks right before moving to the next item. Once all
three are done, do a final pass together through the whole app (Admin + ATM, every menu item) so
you're both comfortable explaining any part of it in viva.
