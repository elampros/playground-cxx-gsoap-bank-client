#include "bank/cli/BankApp.hpp"

#include "Screens.hpp"
#include "bank/Enums.hpp"
#include "bank/cli/Editing.hpp"
#include "bank/cli/ListBrowser.hpp"

namespace bank {
namespace cli {

void BankApp::browseAccounts(Console& console) {
    ListBrowser<Account>(
        "Accounts", [this](const ListQuery& q) { return services_.accounts.list(q); },
        [this](Console& c, Id id) { openAccount(c, id); }, options_.pageSize)
        .run(console);
}

void BankApp::openAccount(Console& console, Id id) {
    for (;;) {
        const Account account = services_.accounts.get(id);
        showRecord(console, account, "Account " + idText(id));
        const std::string action = askAction(
            console, "t transactions \xC2\xB7 c cards \xC2\xB7 o owner \xC2\xB7 r record a transaction "
                     "\xC2\xB7 i issue a card \xC2\xB7 e edit \xC2\xB7 x close \xC2\xB7 d delete");
        if (action.empty()) { return; }
        if (action == "t") {
            guarded(console, [&]() { transactionsOfAccount(console, id); });
        } else if (action == "c") {
            guarded(console, [&]() { cardsOfAccount(console, id); });
        } else if (action == "o" && account.customerId) {
            guarded(console, [&]() { openCustomer(console, *account.customerId); });
        } else if (action == "r") {
            guarded(console, [&]() { recordTransaction(console, Nullable<Id>(id)); });
        } else if (action == "i") {
            guarded(console, [&]() { issueCard(console, Nullable<Id>(id)); });
        } else if (action == "e") {
            guarded(console, [&]() { editAccount(console, id); });
        } else if (action == "x") {
            guarded(console, [&]() { closeAccount(console, id); });
        } else if (action == "d") {
            bool deleted = false;
            guarded(console, [&]() { deleted = deleteAccount(console, id); });
            if (deleted) { return; }
        }
    }
}

void BankApp::transactionsOfAccount(Console& console, Id accountId) {
    const Account account = services_.accounts.get(accountId);
    ListBrowser<Transaction>(
        "Transactions of " + services::accountLabel(account),
        [this, accountId](const ListQuery& q) { return services_.accounts.transactionsOf(accountId, q); },
        [this](Console& c, Id id) { openTransaction(c, id); }, options_.pageSize)
        .run(console);
}

void BankApp::cardsOfAccount(Console& console, Id accountId) {
    const Account account = services_.accounts.get(accountId);
    ListBrowser<Card>(
        "Cards of " + services::accountLabel(account),
        [this, accountId](const ListQuery& q) { return services_.accounts.cardsOf(accountId, q); },
        [this](Console& c, Id id) { openCard(c, id); }, options_.pageSize)
        .run(console);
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
    console.success("Opened account " + number(opened.id) + " (" + services::accountLabel(opened) + ").");
    showRecord(console, opened, "Account " + number(opened.id));
    console.pause();
}

void BankApp::editAccount(Console& console, Id id) {
    const Account current = services_.accounts.get(id);
    console.heading("Edit account " + services::accountLabel(current) + " \xC2\xB7 Enter keeps a value");
    console.dim("Balances change only through transactions and transfers.");
    Account changes;
    ChangeSet changeSet;
    editText(console, changeSet, "Nickname", current.nickname, changes.nickname);
    editChoice(console, changeSet, "Status", enums::accountStatuses(), current.status, changes.status);
    editAmount(console, changeSet, "Interest rate %", current.interestRate, changes.interestRate);
    if (current.type.valueOr("") == "credit") {
        editAmount(console, changeSet, "Credit limit", current.creditLimit, changes.creditLimit);
    }
    if (!confirmChanges(console, changeSet)) { return; }

    services_.accounts.update(id, changes);
    console.success("Account " + idText(id) + " updated.");
}

void BankApp::closeAccount(Console& console, Id id) {
    const Account current = services_.accounts.get(id);
    if (!console.confirm("Close " + services::accountLabel(current) + " (balance " +
                         money(current.balance, current.currency) + ")?")) {
        return;
    }
    Account changes;
    changes.status = std::string("closed");
    services_.accounts.update(id, changes);
    console.success(services::accountLabel(current) + " is closed.");
}

bool BankApp::deleteAccount(Console& console, Id id) {
    const Account current = services_.accounts.get(id);
    showRecord(console, current, "Delete account " + idText(id));
    if (!confirmDelete(console, services::accountLabel(current), id)) { return false; }
    services_.accounts.remove(id);
    console.success("Account " + idText(id) + " deleted.");
    return true;
}

} // namespace cli
} // namespace bank
