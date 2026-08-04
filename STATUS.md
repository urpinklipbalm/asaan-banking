# STATUS - what's done, what's left (read this first, Adeena!)

This is the handoff doc. It's kept up to date with the code as it's built, so if something here
ever disagrees with what you see in the source, trust the source and ping Asma.

## 1. Project status at a glance

**The core system is fully working end-to-end, in two front ends, and all three bonus items
below are now implemented too.** You can clone this repo, run `make run` in `asaanbank/` for the
required console app, and use every required Admin and ATM feature plus SmartSave right now -
nothing is stubbed or missing. There's also a bonus Qt desktop GUI (`asaanbank/gui/`, see README
for build steps) that calls the exact same `BankService::*` functions and reads/writes the exact
same data files, so it's never out of sync with the console app and never duplicates a business
rule. The three items originally scoped to Adeena (see section 3) were built by Asma in both
front ends, since Adeena didn't get to them.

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
| Bonus: transaction search/filter by category & date | Done - console Admin menu + GUI "Search / Filter" tile |
| Bonus: admin review workflow for locked accounts | Done - console Admin menu + GUI "Locked Accounts" tile |
| Bonus: receipt file generation | Done - `Receipts::writeReceipt` in `receipts.cpp` |
| Bonus: GUI version (Qt desktop app) | Done - `asaanbank/gui/` |
| Extra: recursion (recursive binary search), a manual sort, a 2-D array matrix | Done - see [FOCP_CONCEPTS.md](FOCP_CONCEPTS.md) |

## 2. What's fully implemented

- **`account.h`/`.cpp`, `transaction.h`/`.cpp`** - the two core data structs (`Account`,
  `Transaction`) plus enum-to-string helpers used everywhere else.
- **`utils.h`/`.cpp`** - current date/time, unique account number & transaction ID generation
  (derived from the max ID already on file, so it stays correct across restarts), the salted PIN
  hashing functions, string trimming, currency formatting, and the shared business-rule constants
  (`PIN_LENGTH`, `MAX_PIN_ATTEMPTS`, `DAILY_WITHDRAWAL_LIMIT`, `LARGE_WITHDRAWAL_PERCENT`).
  `findAccountIndex` is a recursive binary search (accounts are always kept sorted by account
  number), not a linear scan.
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
- **`bankservice.h`/`.cpp`** - every actual business operation (deposit, withdraw, transfer,
  change PIN, set goal, open/edit/status/PIN-reset an account, end-of-day summary, history) with
  no console or Qt code in it at all - just validation, the change itself, and persisting it.
  Both `atm.cpp`/`admin.cpp` (console) and everything in `gui/` call these same functions, so a
  business rule only ever exists in one place. `computeEndOfDaySummary` also fills in a
  `double byTypeMatrix[2][2]` - today's activity cross-tabulated by account type - see
  [FOCP_CONCEPTS.md](FOCP_CONCEPTS.md).
- **`atm.h`/`.cpp`** - the ATM console screen: gathers input, calls `BankService`, prints the
  result. Login retry loop, the SmartSave category prompt, and the "My Spending" report display
  live here (the data behind them is in `smartsave.h`/`.cpp`).
- **`smartsave.h`/`.cpp`** - pure data logic, no I/O: goal setting/tracking, the large-withdrawal
  check, and the category-spending breakdown (sorted biggest-first with a manual selection sort).
- **`admin.h`/`.cpp`** - the Admin console screen: gathers input, calls `BankService`, prints the
  result. Also contains `searchFilterTransactions` and `reviewLockedAccounts` (see section 3).
- **`main.cpp`** - startup sequence (create data files if missing -> load both -> initialize ID
  counters -> top-level Admin/ATM/Exit menu).
- **`accounts.txt` / `transactions.txt`** - started out seeded with four demo accounts and a
  handful of transactions; now also carries a fifth test account and plenty of extra transactions
  from GUI testing (see README's "Demo accounts" table and section 3.5 below).
- **`gui/`** - a full Qt desktop front end (bonus "GUI version" feature) over the exact same
  `BankService` functions and data files: `MainWindow` + `HomePage`/`AtmLoginPage`/
  `AtmDashboardPage`/`AdminDashboardPage` + one dialog per form action in `gui/dialogs/`, styled
  from `theme.h`, with an animated tick confirmation (`SuccessToast`) on successful ATM actions.
  See the README's "Quick start - desktop GUI" section to build and run it, and section 3.5
  below for the visual redesign pass on top of the first working version.

## 3. The three bonus items (originally scoped to Adeena) - now done

All three were implemented by Asma, in both the console app and the GUI, since Adeena didn't get
to them. Kept here for reference on where the logic lives.

### Item 1 - Transaction search/filter
Filters the transaction list by an optional category substring (case-insensitive) and/or an
optional `"YYYY-MM-DD"` from/to date range (matched against the first 10 characters of
`Transaction::timestamp`), then displays the results.
- Console: `Admin::searchFilterTransactions` in `admin.cpp`, using
  `Validation::isValidDateString` and `UI::printTransactionsTable`.
- GUI: `AdminDashboardPage::onSearchFilterTransactions` in `gui/AdminDashboardPage.cpp` - a
  dialog with a category field, optional from/to `QDateEdit`s, and a live-updating results table.

### Item 2 - Review locked accounts
Lists every account where `failedPinAttempts >= MAX_PIN_ATTEMPTS` (`utils.h`), lets the admin
pick one, and unlocks it by setting a fresh PIN via the existing
`BankService::resetPinAndClearLockout`.
- Console: `Admin::reviewLockedAccounts` in `admin.cpp`, using `UI::printAccountsTable`.
- GUI: `AdminDashboardPage::onReviewLockedAccounts` in `gui/AdminDashboardPage.cpp` - lists locked
  accounts in a table and reuses the existing `PinResetDialog` to collect the new PIN.

### Item 3 - Receipt file generation
`Receipts::writeReceipt` (`receipts.cpp`) writes bank name, transaction ID, a masked account
number (last 3 digits only), holder name, type, amount, category, timestamp, and resulting
balance to `receipt_<transactionId>.txt` - never the PIN. It's called from `bankservice.cpp`'s
`deposit`/`withdraw`/`transfer`, so both front ends get it automatically with no GUI-specific
code needed. Verified manually: a deposit through the console app produced a correct
`receipt_18.txt`.

## 3.5. GUI visual redesign (Asma, after the first working version)

The first version of the GUI (still described accurately in section 2) worked end-to-end but
looked flat and unfinished in a few places. This pass fixed that without touching any backend
logic - every change below is GUI-only, in `asaanbank/gui/`:

- **Solid colors instead of gradients** - the home screen's two nav buttons and the balance
  card's "credit card" panel were gradients; both are flat colors now (`HomePage.cpp`,
  `BalanceCard.cpp`).
- **A real ATM dashboard** instead of just a balance card + action tiles: a "This Week" bar
  chart (deposits vs. withdrawals per day, with a proper y-axis), a "Top Categories" breakdown
  with proportional progress bars, and a "Recent Transactions" list that shows *who* a transfer
  was to/from (looked up via `linkedTransactionId`), not just its category. New reusable
  widgets: `BarChart.h/.cpp`, `StatCard.h/.cpp` (also used for the Admin dashboard's headline
  numbers).
- **Category dropdowns** (`Categories.h`, editable `QComboBox` in `AmountCategoryDialog` and
  `TransferDialog`) instead of free-text category fields, so spending naturally groups into a
  consistent set instead of splintering into near-duplicate typed categories.
- **Deposit/Withdraw/Transfer promoted to prominent buttons** right under the balance card;
  "My Spending" was removed as a separate dialog since the dashboard now shows that breakdown
  directly.
- **Layout/scroll fix** - the dashboard's content could exceed the window height with nothing to
  scroll, which silently compressed widgets below their minimum size (cards overlapping, a
  chart collapsing to a sliver). Wrapped in a `QScrollArea`.
- Smaller polish: the Admin Quick Actions tiles reflow as centered rows instead of a grid with an
  orphaned last tile; dropdown/date-picker popups are styled to match the rest of the app instead
  of falling back to the OS's native (dark, on macOS) popup; the Logout button's red is toned
  down; a fifth demo account (100004, Sohaib Amir, PIN 1212) got added along the way while
  testing the transfer counterparty display and was kept rather than deleted.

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
  reality - Asma built the full working core, the three bonus items above, and the whole GUI
  (see section 3.5). Worth updating before final submission so the report matches what we
  actually did.
- PIN length is fixed at 4 digits (`PIN_LENGTH` in `utils.h`) - fine to change if we want, just
  a constant.
- Daily withdrawal limit is currently Rs. 50,000 and the "large withdrawal" confirmation
  threshold is 50% of balance (both constants in `utils.h`) - adjust if these feel off for the
  demo.

## 6. Before final submission

- Update the proposal's division-of-work table (see the open question above).
- Do a final pass together through the whole app (Admin + ATM, every menu item, both front ends)
  so you're both comfortable explaining any part of it in viva.
- `accounts.txt`/`transactions.txt` currently hold live testing data (balances that have grown
  well past the original seed values, plus the 100004 test account) rather than the original
  clean numbers - fine for demoing, but worth knowing before you read them expecting round
  numbers.
