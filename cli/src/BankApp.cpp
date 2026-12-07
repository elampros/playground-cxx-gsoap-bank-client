#include "bank/cli/BankApp.hpp"

#include <sstream>

#include "bank/Enums.hpp"
#include "bank/cli/ListBrowser.hpp"
#include "bank/cli/Table.hpp"
#include "bank/cli/Views.hpp"

namespace bank {
namespace cli {

using services::BankServices;

namespace {

template <class T>
void showRecord(Console& console, const T& record, const std::string& title) {
    console.heading(title);
    printDetails(console.out(), View<T>::details(record));
}

std::string idText(Id id) {
    std::ostringstream out;
    out << id;
    return out.str();
}

} // namespace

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
        .add("Create a customer", [this](Console& c) { createCustomer(c); });
    return menu;
}

Menu BankApp::accountsMenu() {
    Menu menu("Accounts");
    menu.add("Browse accounts", [this](Console& c) { browseAccounts(c); })
        .add("Show an account", [this](Console& c) { openAccount(c, c.askId("Account id")); })
        .add("Transactions of an account",
             [this](Console& c) { transactionsOfAccount(c, c.askId("Account id")); })
        .add("Cards of an account", [this](Console& c) { cardsOfAccount(c, c.askId("Account id")); })
        .add("Open an account", [this](Console& c) { openNewAccount(c); });
    return menu;
}

Menu BankApp::cardsMenu() {
    Menu menu("Cards");
    menu.add("Browse cards", [this](Console& c) { browseCards(c); })
        .add("Show a card", [this](Console& c) { openCard(c, c.askId("Card id")); });
    return menu;
}

Menu BankApp::transactionsMenu() {
    Menu menu("Transactions");
    menu.add("Browse transactions", [this](Console& c) { browseTransactions(c); })
        .add("Show a transaction",
             [this](Console& c) { openTransaction(c, c.askId("Transaction id")); });
    return menu;
}

Menu BankApp::transfersMenu() {
    Menu menu("Transfers");
    menu.add("Browse transfers", [this](Console& c) { browseTransfers(c); })
        .add("Show a transfer", [this](Console& c) { openTransfer(c, c.askId("Transfer id")); })
        .add("Make a transfer", [this](Console& c) { newTransfer(c); });
    return menu;
}

Menu BankApp::fxMenu() {
    Menu menu("FX rates");
    menu.add("Browse FX rates", [this](Console& c) { browseFxRates(c); })
        .add("Convert an amount", [this](Console& c) { convertCurrency(c); });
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
//  browsing
// ---------------------------------------------------------------------------

void BankApp::browseCustomers(Console& console) {
    ListBrowser<Customer>(
        "Customers", [this](const ListQuery& q) { return services_.customers.list(q); },
        [this](Console& c, Id id) { openCustomer(c, id); }, options_.pageSize)
        .run(console);
}

void BankApp::browseAccounts(Console& console) {
    ListBrowser<Account>(
        "Accounts", [this](const ListQuery& q) { return services_.accounts.list(q); },
        [this](Console& c, Id id) { openAccount(c, id); }, options_.pageSize)
        .run(console);
}

void BankApp::browseCards(Console& console) {
    ListBrowser<Card>(
        "Cards", [this](const ListQuery& q) { return services_.cards.list(q); },
        [this](Console& c, Id id) { openCard(c, id); }, options_.pageSize)
        .run(console);
}

void BankApp::browseTransactions(Console& console) {
    ListBrowser<Transaction>(
        "Transactions", [this](const ListQuery& q) { return services_.transactions.list(q); },
        [this](Console& c, Id id) { openTransaction(c, id); }, options_.pageSize)
        .run(console);
}

void BankApp::browseTransfers(Console& console) {
    ListBrowser<Transfer>(
        "Transfers", [this](const ListQuery& q) { return services_.transfers.list(q); },
        [this](Console& c, Id id) { openTransfer(c, id); }, options_.pageSize)
        .run(console);
}

void BankApp::browseFxRates(Console& console) {
    ListBrowser<FxRate>(
        "FX rates", [this](const ListQuery& q) { return services_.fxRates.list(q); },
        [this](Console& c, Id id) { openFxRate(c, id); }, options_.pageSize)
        .run(console);
}

void BankApp::accountsOfCustomer(Console& console, Id customerId) {
    const Customer customer = services_.customers.get(customerId);
    ListBrowser<Account>(
        "Accounts of " + customer.name.valueOr("customer " + idText(customerId)),
        [this, customerId](const ListQuery& q) { return services_.customers.accountsOf(customerId, q); },
        [this](Console& c, Id id) { openAccount(c, id); }, options_.pageSize)
        .run(console);
}

void BankApp::transactionsOfAccount(Console& console, Id accountId) {
    const Account account = services_.accounts.get(accountId);
    ListBrowser<Transaction>(
        "Transactions of " + account.number.valueOr("account " + idText(accountId)),
        [this, accountId](const ListQuery& q) { return services_.accounts.transactionsOf(accountId, q); },
        [this](Console& c, Id id) { openTransaction(c, id); }, options_.pageSize)
        .run(console);
}

void BankApp::cardsOfAccount(Console& console, Id accountId) {
    const Account account = services_.accounts.get(accountId);
    ListBrowser<Card>(
        "Cards of " + account.number.valueOr("account " + idText(accountId)),
        [this, accountId](const ListQuery& q) { return services_.accounts.cardsOf(accountId, q); },
        [this](Console& c, Id id) { openCard(c, id); }, options_.pageSize)
        .run(console);
}

// ---------------------------------------------------------------------------
//  single records, with what can be reached from them
// ---------------------------------------------------------------------------

void BankApp::openCustomer(Console& console, Id id) {
    const Customer customer = services_.customers.get(id);
    showRecord(console, customer, "Customer " + idText(id));
    console.dim("a accounts \xC2\xB7 Enter back");
    if (console.readLine("> ") == "a") { accountsOfCustomer(console, id); }
}

void BankApp::openAccount(Console& console, Id id) {
    const Account account = services_.accounts.get(id);
    showRecord(console, account, "Account " + idText(id));
    console.dim("t transactions \xC2\xB7 c cards \xC2\xB7 o owner \xC2\xB7 Enter back");
    const std::string answer = console.readLine("> ");
    if (answer == "t") {
        transactionsOfAccount(console, id);
    } else if (answer == "c") {
        cardsOfAccount(console, id);
    } else if (answer == "o" && account.customerId) {
        openCustomer(console, *account.customerId);
    }
}

void BankApp::openCard(Console& console, Id id) {
    const Card card = services_.cards.get(id);
    showRecord(console, card, "Card " + idText(id));
    console.dim("a account \xC2\xB7 Enter back");
    if (console.readLine("> ") == "a" && card.accountId) { openAccount(console, *card.accountId); }
}

void BankApp::openTransaction(Console& console, Id id) {
    const Transaction transaction = services_.transactions.get(id);
    showRecord(console, transaction, "Transaction " + idText(id));
    console.dim("a account \xC2\xB7 Enter back");
    if (console.readLine("> ") == "a" && transaction.accountId) {
        openAccount(console, *transaction.accountId);
    }
}

void BankApp::openTransfer(Console& console, Id id) {
    const Transfer transfer = services_.transfers.get(id);
    showRecord(console, transfer, "Transfer " + idText(id));
    console.dim("f from account \xC2\xB7 t to account \xC2\xB7 Enter back");
    const std::string answer = console.readLine("> ");
    if (answer == "f" && transfer.fromAccountId) {
        openAccount(console, *transfer.fromAccountId);
    } else if (answer == "t" && transfer.toAccountId) {
        openAccount(console, *transfer.toAccountId);
    }
}

void BankApp::openFxRate(Console& console, Id id) {
    showRecord(console, services_.fxRates.get(id), "FX rate " + idText(id));
    console.pause();
}

// ---------------------------------------------------------------------------
//  writes
// ---------------------------------------------------------------------------

void BankApp::createCustomer(Console& console) {
    console.heading("New customer");
    console.dim("Fields marked optional may be left empty.");
    Customer draft;
    draft.name = console.askText("Name");
    draft.email = console.askText("Email");
    draft.phone = console.askOptionalText("Phone");
    draft.dateOfBirth = console.askOptionalText("Date of birth, YYYY-MM-DD");
    draft.segment = console.askOptionalChoice("Segment", enums::customerSegments());

    console.blank();
    printDetails(console.out(), View<Customer>::details(draft));
    if (!console.confirm("Create this customer?")) {
        console.warning("Nothing was created.");
        return;
    }
    const Customer created = services_.customers.create(draft);
    console.success("Created customer " + number(created.id) + ".");
    showRecord(console, created, "Customer " + number(created.id));
    console.pause();
}

void BankApp::openNewAccount(Console& console) {
    console.heading("New account");
    Account draft;
    const Id customerId = console.askId("Customer id");
    const Customer owner = services_.customers.get(customerId);
    console.dim("  for " + text(owner.name) + " <" + text(owner.email) + ">");
    draft.customerId = customerId;
    draft.type = console.askChoice("Type", enums::accountTypes());
    draft.currency = console.askOptionalText("Currency, e.g. EUR");
    draft.nickname = console.askOptionalText("Nickname");
    if (*draft.type == "credit") { draft.creditLimit = console.askOptionalAmount("Credit limit"); }

    console.blank();
    printDetails(console.out(), View<Account>::details(draft));
    if (!console.confirm("Open this account?")) {
        console.warning("Nothing was opened.");
        return;
    }
    const Account opened = services_.accounts.open(draft);
    console.success("Opened account " + number(opened.id) + " (" + text(opened.number) + ").");
    showRecord(console, opened, "Account " + number(opened.id));
    console.pause();
}

void BankApp::newTransfer(Console& console) {
    console.heading("New transfer");
    services::TransferRequest request;

    request.fromAccountId = console.askId("From account id");
    const Account from = services_.accounts.get(request.fromAccountId);
    console.dim("  " + text(from.number) + " \xC2\xB7 " + text(from.type) + " \xC2\xB7 available " +
                money(from.available, from.currency));

    request.toAccountId = console.askId("To account id");
    const Account to = services_.accounts.get(request.toAccountId);
    console.dim("  " + text(to.number) + " \xC2\xB7 " + text(to.type) + " \xC2\xB7 " +
                text(to.currency));

    request.amount = console.askAmount("Amount" + (from.currency ? " in " + *from.currency : std::string()));
    request.description = console.askOptionalText("Description");

    console.blank();
    console.info("Move " + money(request.amount, from.currency) + " from " + text(from.number) +
                 " to " + text(to.number) + "?");
    if (!console.confirm("Make the transfer?")) {
        console.warning("Nothing was moved.");
        return;
    }
    const Transfer done = services_.transfers.transfer(request);
    console.success("Transfer " + number(done.id) + ": " + text(done.status) + ".");
    showRecord(console, done, "Transfer " + number(done.id));
    console.pause();
}

// ---------------------------------------------------------------------------
//  the rest
// ---------------------------------------------------------------------------

void BankApp::convertCurrency(Console& console) {
    console.heading("Convert");
    const double amount = console.askAmount("Amount");
    const std::string from = console.askText("From currency, e.g. USD");
    const std::string to = console.askText("To currency, e.g. EUR");

    const services::Conversion result = services_.fxRates.convert(amount, from, to);
    std::ostringstream rate;
    rate << "1 " << result.from << " = " << decimal(result.rate, 6) << " " << result.to;
    if (result.inverted) { rate << " (inverse of the " << result.to << "/" << result.from << " quote)"; }

    console.blank();
    console.success(money(result.amount, result.from) + " = " + money(result.result, result.to));
    console.dim(rate.str() + (result.asOf ? ", as of " + shortTime(result.asOf) : std::string()));
    console.pause();
}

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
