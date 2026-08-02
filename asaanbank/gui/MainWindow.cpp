#include "MainWindow.h"
#include "HomePage.h"
#include "AtmLoginPage.h"
#include "AtmDashboardPage.h"
#include "AdminDashboardPage.h"
#include "fileHandler.h"
#include "utils.h"

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    // Same startup sequence as main.cpp for the console app: create the
    // data files if missing, load both, then seed the id counters from
    // whatever's already on disk so new ids never collide.
    FileHandler::ensureDataFilesExist();
    accounts = FileHandler::loadAllAccounts();
    transactions = FileHandler::loadAllTransactions();
    Utils::initIdCounters(accounts, transactions);

    setWindowTitle("Asaan Bank");
    resize(980, 680);
    setMinimumSize(820, 600);

    stack = new QStackedWidget(this);
    homePage = new HomePage(stack);
    atmLoginPage = new AtmLoginPage(accounts, stack);
    atmDashboardPage = new AtmDashboardPage(accounts, transactions, stack);
    adminDashboardPage = new AdminDashboardPage(accounts, transactions, stack);

    stack->addWidget(homePage);
    stack->addWidget(atmLoginPage);
    stack->addWidget(atmDashboardPage);
    stack->addWidget(adminDashboardPage);
    stack->setCurrentWidget(homePage);
    setCentralWidget(stack);

    connect(homePage, &HomePage::atmRequested, this, [this]() {
        atmLoginPage->resetForm();
        stack->setCurrentWidget(atmLoginPage);
    });
    connect(homePage, &HomePage::adminRequested, this, [this]() {
        adminDashboardPage->refresh();
        stack->setCurrentWidget(adminDashboardPage);
    });
    connect(atmLoginPage, &AtmLoginPage::backRequested, this, [this]() {
        stack->setCurrentWidget(homePage);
    });
    connect(atmLoginPage, &AtmLoginPage::loginSucceeded, this, [this](int accountIndex) {
        atmDashboardPage->openSession(accountIndex);
        stack->setCurrentWidget(atmDashboardPage);
    });
    connect(atmDashboardPage, &AtmDashboardPage::logoutRequested, this, [this]() {
        stack->setCurrentWidget(homePage);
    });
    connect(adminDashboardPage, &AdminDashboardPage::backRequested, this, [this]() {
        stack->setCurrentWidget(homePage);
    });
}
