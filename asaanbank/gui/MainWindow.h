// The top-level window. Owns the account/transaction data (loaded once at
// startup, exactly like main.cpp does for the console app) and a
// QStackedWidget of pages that all share it by reference. This is the
// GUI's equivalent of main.cpp's top-level menu loop.
#pragma once
#include <QMainWindow>
#include <QStackedWidget>
#include <vector>
#include "account.h"
#include "transaction.h"

class HomePage;
class AtmLoginPage;
class AtmDashboardPage;
class AdminDashboardPage;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    std::vector<Account> accounts;
    std::vector<Transaction> transactions;

    QStackedWidget* stack;
    HomePage* homePage;
    AtmLoginPage* atmLoginPage;
    AtmDashboardPage* atmDashboardPage;
    AdminDashboardPage* adminDashboardPage;
};
