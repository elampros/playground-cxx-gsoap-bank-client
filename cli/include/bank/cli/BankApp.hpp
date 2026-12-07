// bank/cli/BankApp.hpp - the menus and screens of the bank client.
//
// Given the services and a console, nothing else: it does not know how the
// services reach the bank. The screens of each record kind live in their own
// source file (cli/src/*Screens.cpp).
#ifndef BANK_CLI_BANK_APP_HPP
#define BANK_CLI_BANK_APP_HPP

#include <string>

#include "bank/cli/Console.hpp"
#include "bank/cli/Menu.hpp"
#include "bank/services/BankServices.hpp"

namespace bank {
namespace cli {

struct UiOptions {
    int pageSize;
    std::string endpointLabel;   // shown in the main menu

    UiOptions() : pageSize(15) {}
};

class BankApp {
public:
    BankApp(services::BankServices& services, Console& console, const UiOptions& options);

    /// Runs the main menu until the user leaves or the input ends.
    void run();

    /// The whole menu tree; exposed for tests.
    Menu mainMenu();

private:
    Menu customersMenu();
    Menu accountsMenu();
    Menu cardsMenu();
    Menu transactionsMenu();
    Menu transfersMenu();
    Menu fxMenu();
    Menu sessionMenu();

    // customers (CustomerScreens.cpp)
    void browseCustomers(Console& console);
    void openCustomer(Console& console, Id id);
    void accountsOfCustomer(Console& console, Id customerId);
    void createCustomer(Console& console);
    void editCustomer(Console& console, Id id);
    bool deleteCustomer(Console& console, Id id);

    // accounts (AccountScreens.cpp)
    void browseAccounts(Console& console);
    void openAccount(Console& console, Id id);
    void transactionsOfAccount(Console& console, Id accountId);
    void cardsOfAccount(Console& console, Id accountId);
    void openNewAccount(Console& console);
    void editAccount(Console& console, Id id);
    void closeAccount(Console& console, Id id);
    bool deleteAccount(Console& console, Id id);

    // cards (CardScreens.cpp)
    void browseCards(Console& console);
    void openCard(Console& console, Id id);
    void issueCard(Console& console, const Nullable<Id>& accountId);
    void editCard(Console& console, Id id);
    void toggleCardBlock(Console& console, Id id);
    bool deleteCard(Console& console, Id id);

    // transactions (TransactionScreens.cpp)
    void browseTransactions(Console& console);
    void openTransaction(Console& console, Id id);
    void recordTransaction(Console& console, const Nullable<Id>& accountId);
    void editTransaction(Console& console, Id id);
    void reverseTransaction(Console& console, Id id);
    bool deleteTransaction(Console& console, Id id);

    // transfers (TransferScreens.cpp)
    void browseTransfers(Console& console);
    void openTransfer(Console& console, Id id);
    void newTransfer(Console& console);
    void editTransfer(Console& console, Id id);
    bool deleteTransfer(Console& console, Id id);

    // FX rates (FxScreens.cpp)
    void browseFxRates(Console& console);
    void openFxRate(Console& console, Id id);
    void convertCurrency(Console& console);
    void quoteRate(Console& console);
    void editRate(Console& console, Id id);
    bool deleteRate(Console& console, Id id);

    // session (BankApp.cpp)
    void showSession(Console& console);
    void resetSession(Console& console);
    std::string sessionLine() const;

    services::BankServices& services_;
    Console& console_;
    UiOptions options_;
};

} // namespace cli
} // namespace bank

#endif
