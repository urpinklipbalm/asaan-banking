cmake_minimum_required(VERSION 3.16)
project(AsaanBankGUI LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

# The backend (structs, validation, file handling, business logic) lives
# one directory up and is shared verbatim with the console app - nothing
# here is GUI-specific except main.cpp, MainWindow, the pages, and dialogs.
set(BACKEND_DIR ${CMAKE_CURRENT_SOURCE_DIR}/..)

add_executable(asaanbank_gui
    main.cpp
    MainWindow.cpp
    HomePage.cpp
    AtmLoginPage.cpp
    AtmDashboardPage.cpp
    AdminDashboardPage.cpp
    SuccessToast.cpp
    BalanceCard.cpp
    IconTile.cpp
    StatCard.cpp
    BarChart.cpp
    dialogs/AmountCategoryDialog.cpp
    dialogs/TransferDialog.cpp
    dialogs/ChangePinDialog.cpp
    dialogs/GoalDialog.cpp
    dialogs/OpenAccountDialog.cpp
    dialogs/EditAccountDialog.cpp
    dialogs/PinResetDialog.cpp
    dialogs/StatusDialog.cpp
    ${BACKEND_DIR}/account.cpp
    ${BACKEND_DIR}/transaction.cpp
    ${BACKEND_DIR}/utils.cpp
    ${BACKEND_DIR}/validation.cpp
    ${BACKEND_DIR}/fileHandler.cpp
    ${BACKEND_DIR}/bankservice.cpp
    ${BACKEND_DIR}/smartsave.cpp
    ${BACKEND_DIR}/receipts.cpp
)

target_include_directories(asaanbank_gui PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${BACKEND_DIR}
)

target_link_libraries(asaanbank_gui PRIVATE Qt6::Widgets)

# Build straight into asaanbank/ so the GUI reads/writes the exact same
# accounts.txt / transactions.txt as the console app.
set_target_properties(asaanbank_gui PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${BACKEND_DIR}
)
