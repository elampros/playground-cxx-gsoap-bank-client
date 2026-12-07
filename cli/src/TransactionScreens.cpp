#include "bank/cli/BankApp.hpp"

#include "Screens.hpp"
#include "bank/Enums.hpp"
#include "bank/cli/Editing.hpp"
#include "bank/cli/ListBrowser.hpp"

namespace bank {
namespace cli {

void BankApp::browseTransactions(Console& console) {
    ListBrowser<Transaction>(
        "Transactions", [this](const ListQuery& q) { return services_.transactions.list(q); },
        [this](Console& c, Id id) { openTransaction(c, id); }, options_.pageSize)
        .run(console);
}

void BankApp::openTransaction(Console& console, Id id) {
    for (;;) {
        const Transaction transaction = services_.transactions.get(id);
        showRecord(console, transaction, "Transaction " + idText(id));
        const std::string action = askAction(
            console, "a account \xC2\xB7 e edit \xC2\xB7 r reverse \xC2\xB7 d delete (pending)");
        if (action.empty()) { return; }
        if (action == "a" && transaction.accountId) {
            guarded(console, [&]() { openAccount(console, *transaction.accountId); });
        } else if (action == "e") {
            guarded(console, [&]() { editTransaction(console, id); });
        } else if (action == "r") {
            guarded(console, [&]() { reverseTransaction(console, id); });
        } else if (action == "d") {
            bool deleted = false;
            guarded(console, [&]() { deleted = deleteTransaction(console, id); });
            if (deleted) { return; }
        }
    }
}

void BankApp::recordTransaction(Console& console, const Nullable<Id>& accountId) {
    console.heading("New transaction");
    Transaction draft;
    draft.accountId = accountId ? *accountId : console.askId("Account id");
    const Account account = services_.accounts.get(*draft.accountId);
    console.dim("  " + services::accountLabel(account) + " \xC2\xB7 " + text(account.currency) +
                " \xC2\xB7 balance " + money(account.balance, account.currency));
    draft.type = console.askChoice("Type", enums::transactionTypes());
    console.dim("  negative takes money out of the account, positive puts it in");
    draft.amount = console.askAmount("Amount" + (account.currency ? " in " + *account.currency : std::string()));
    draft.description = console.askOptionalText("Description");
    draft.merchant = console.askOptionalText("Merchant");
    draft.category = console.askOptionalChoice("Category", enums::transactionCategories());
    draft.cardId = console.askOptionalId("Card id");
    draft.bookedAt = console.askOptionalText("Booked at, YYYY-MM-DD HH:MM UTC (default: now)");
    if (console.confirm("Leave it pending rather than posted?")) { draft.status = std::string("pending"); }

    if (!console.confirm("Record this transaction?")) {
        console.warning("Nothing was recorded.");
        return;
    }
    const Transaction recorded = services_.transactions.record(draft);
    console.success("Recorded transaction " + number(recorded.id) + ".");
    showRecord(console, recorded, "Transaction " + number(recorded.id));
    console.pause();
}

void BankApp::editTransaction(Console& console, Id id) {
    const Transaction current = services_.transactions.get(id);
    console.heading("Edit transaction " + idText(id) + " \xC2\xB7 Enter keeps a value");
    console.dim("Amounts, accounts and dates are history: reverse the transaction to undo it.");
    Transaction changes;
    ChangeSet changeSet;
    editText(console, changeSet, "Description", current.description, changes.description);
    editText(console, changeSet, "Merchant", current.merchant, changes.merchant);
    editChoice(console, changeSet, "Category", enums::transactionCategories(), current.category,
               changes.category);
    if (!confirmChanges(console, changeSet)) { return; }

    services_.transactions.update(id, changes);
    console.success("Transaction " + idText(id) + " updated.");
}

void BankApp::reverseTransaction(Console& console, Id id) {
    const Transaction current = services_.transactions.get(id);
    if (!console.confirm("Reverse " + money(current.amount, current.currency) + " \"" +
                         text(current.description) + "\"?")) {
        return;
    }
    services_.transactions.reverse(id);
    console.success("Transaction " + idText(id) + " is reversed.");
}

bool BankApp::deleteTransaction(Console& console, Id id) {
    const Transaction current = services_.transactions.get(id);
    showRecord(console, current, "Delete transaction " + idText(id));
    if (!confirmDelete(console, "transaction " + idText(id), id)) { return false; }
    services_.transactions.remove(id);
    console.success("Transaction " + idText(id) + " deleted.");
    return true;
}

} // namespace cli
} // namespace bank
