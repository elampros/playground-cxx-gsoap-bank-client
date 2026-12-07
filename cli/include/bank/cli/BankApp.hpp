// bank/cli/BankApp.hpp - the menus and screens of the bank client.
//
// Given the services and a console, nothing else: it does not know how the
// services reach the bank.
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

    // screens
    void browseCustomers(Console& console);
    void browseAccounts(Console& console);
    void browseCards(Console& console);
    void browseTransactions(Console& console);
    void browseTransfers(Console& console);
    void browseFxRates(Console& console);

    void openCustomer(Console& console, Id id);
    void openAccount(Console& console, Id id);
    void openCard(Console& console, Id id);
    void openTransaction(Console& console, Id id);
    void openTransfer(Console& console, Id id);
    void openFxRate(Console& console, Id id);

    void accountsOfCustomer(Console& console, Id customerId);
    void transactionsOfAccount(Console& console, Id accountId);
    void cardsOfAccount(Console& console, Id accountId);

    void createCustomer(Console& console);
    void openNewAccount(Console& console);
    void newTransfer(Console& console);
    void convertCurrency(Console& console);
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
