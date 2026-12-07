#include "bank/cli/BankApp.hpp"

#include <sstream>

#include "Screens.hpp"

namespace bank {
namespace cli {

using services::BankServices;

BankApp::BankApp(BankServices& services, Console& console, const UiOptions& options)
    : services_(services), console_(console), options_(options) {}

void BankApp::run() {
    try {
        mainMenu().run(console_, std::string(), "Exit");
    } catch (const InputClosed&) {
        // Ctrl-D: leave as if 0 was picked.
    }
    console_.info("Bye.");
}

std::string BankApp::sessionLine() const {
    const SessionInfo session = services_.session();
    std::ostringstream line;
    if (!options_.endpointLabel.empty()) { line << options_.endpointLabel << " \xC2\xB7 "; }
    if (session.active) {
        line << "session: " << session.writes << (session.writes == 1 ? " write" : " writes")
             << " kept";
    } else {
        line << "session: none (pristine data)";
    }
    return line.str();
}

// ---------------------------------------------------------------------------
//  menus
// ---------------------------------------------------------------------------

Menu BankApp::mainMenu() {
    Menu menu("Bank");
    menu.status([this]() { return sessionLine(); })
        .add("Customers", customersMenu())
        .add("Accounts", accountsMenu())
        .add("Cards", cardsMenu())
        .add("Transactions", transactionsMenu())
        .add("Transfers", transfersMenu())
        .add("FX rates", fxMenu())
        .add("Session", sessionMenu());
    return menu;
}

Menu BankApp::customersMenu() {
    Menu menu("Customers");
    menu.add("Browse customers", [this](Console& c) { browseCustomers(c); })
        .add("Show a customer", [this](Console& c) { openCustomer(c, c.askId("Customer id")); })
        .add("Accounts of a customer",
             [this](Console& c) { accountsOfCustomer(c, c.askId("Customer id")); })
        .add("Create a customer", [this](Console& c) { createCustomer(c); })
        .add("Edit a customer", [this](Console& c) { editCustomer(c, c.askId("Customer id")); })
        .add("Delete a customer", [this](Console& c) { deleteCustomer(c, c.askId("Customer id")); });
    return menu;
}

Menu BankApp::accountsMenu() {
    Menu menu("Accounts");
    menu.add("Browse accounts", [this](Console& c) { browseAccounts(c); })
        .add("Show an account", [this](Console& c) { openAccount(c, c.askId("Account id")); })
        .add("Transactions of an account",
             [this](Console& c) { transactionsOfAccount(c, c.askId("Account id")); })
        .add("Cards of an account", [this](Console& c) { cardsOfAccount(c, c.askId("Account id")); })
        .add("Open an account", [this](Console& c) { openNewAccount(c); })
        .add("Edit an account", [this](Console& c) { editAccount(c, c.askId("Account id")); })
        .add("Close an account", [this](Console& c) { closeAccount(c, c.askId("Account id")); })
        .add("Delete an account", [this](Console& c) { deleteAccount(c, c.askId("Account id")); });
    return menu;
}

Menu BankApp::cardsMenu() {
    Menu menu("Cards");
    menu.add("Browse cards", [this](Console& c) { browseCards(c); })
        .add("Show a card", [this](Console& c) { openCard(c, c.askId("Card id")); })
        .add("Issue a card", [this](Console& c) { issueCard(c, null); })
        .add("Edit a card", [this](Console& c) { editCard(c, c.askId("Card id")); })
        .add("Block or unblock a card", [this](Console& c) { toggleCardBlock(c, c.askId("Card id")); })
        .add("Delete a card", [this](Console& c) { deleteCard(c, c.askId("Card id")); });
    return menu;
}

Menu BankApp::transactionsMenu() {
    Menu menu("Transactions");
    menu.add("Browse transactions", [this](Console& c) { browseTransactions(c); })
        .add("Show a transaction",
             [this](Console& c) { openTransaction(c, c.askId("Transaction id")); })
        .add("Record a transaction", [this](Console& c) { recordTransaction(c, null); })
        .add("Edit a transaction",
             [this](Console& c) { editTransaction(c, c.askId("Transaction id")); })
        .add("Reverse a transaction",
             [this](Console& c) { reverseTransaction(c, c.askId("Transaction id")); })
        .add("Delete a pending transaction",
             [this](Console& c) { deleteTransaction(c, c.askId("Transaction id")); });
    return menu;
}

Menu BankApp::transfersMenu() {
    Menu menu("Transfers");
    menu.add("Browse transfers", [this](Console& c) { browseTransfers(c); })
        .add("Show a transfer", [this](Console& c) { openTransfer(c, c.askId("Transfer id")); })
        .add("Make a transfer", [this](Console& c) { newTransfer(c); })
        .add("Edit a transfer's description",
             [this](Console& c) { editTransfer(c, c.askId("Transfer id")); })
        .add("Delete a pending or failed transfer",
             [this](Console& c) { deleteTransfer(c, c.askId("Transfer id")); });
    return menu;
}

Menu BankApp::fxMenu() {
    Menu menu("FX rates");
    menu.add("Browse FX rates", [this](Console& c) { browseFxRates(c); })
        .add("Convert an amount", [this](Console& c) { convertCurrency(c); })
        .add("Quote a new pair", [this](Console& c) { quoteRate(c); })
        .add("Update a rate", [this](Console& c) { editRate(c, c.askId("FX rate id")); })
        .add("Delete a rate", [this](Console& c) { deleteRate(c, c.askId("FX rate id")); });
    return menu;
}

Menu BankApp::sessionMenu() {
    Menu menu("Session");
    menu.status([this]() { return sessionLine(); })
        .add("What is the session?", [this](Console& c) { showSession(c); })
        .add("Start over (forget my writes)", [this](Console& c) { resetSession(c); });
    return menu;
}

// ---------------------------------------------------------------------------
//  session
// ---------------------------------------------------------------------------

void BankApp::showSession(Console& console) {
    console.heading("The session");
    console.info("The bank is a test service: it never stores your writes. It answers each one");
    console.info("with a session token that carries every change so far, and each request");
    console.info("sends the token back, so you see your own customers, accounts and transfers.");
    console.info("The client does that for you. Starting over drops the token: the data is");
    console.info("back to how the service ships it.");
    console.blank();
    console.dim(sessionLine());
    console.pause();
}

void BankApp::resetSession(Console& console) {
    const SessionInfo session = services_.session();
    if (!session.active) {
        console.info("There is no session yet: the data is already pristine.");
        console.pause();
        return;
    }
    if (console.confirm("Forget your " + idText(session.writes) + " write(s)?")) {
        services_.resetSession();
        console.success("Started over.");
    }
}

} // namespace cli
} // namespace bank
