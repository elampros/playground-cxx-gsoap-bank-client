#include "bank/cli/BankApp.hpp"

#include "Screens.hpp"
#include "bank/cli/Editing.hpp"
#include "bank/cli/ListBrowser.hpp"

namespace bank {
namespace cli {

void BankApp::browseTransfers(Console& console) {
    ListBrowser<Transfer>(
        "Transfers", [this](const ListQuery& q) { return services_.transfers.list(q); },
        [this](Console& c, Id id) { openTransfer(c, id); }, options_.pageSize)
        .run(console);
}

void BankApp::openTransfer(Console& console, Id id) {
    for (;;) {
        const Transfer transfer = services_.transfers.get(id);
        showRecord(console, transfer, "Transfer " + idText(id));
        const std::string action = askAction(
            console, "f from account \xC2\xB7 t to account \xC2\xB7 e edit \xC2\xB7 d delete");
        if (action.empty()) { return; }
        if (action == "f" && transfer.fromAccountId) {
            guarded(console, [&]() { openAccount(console, *transfer.fromAccountId); });
        } else if (action == "t" && transfer.toAccountId) {
            guarded(console, [&]() { openAccount(console, *transfer.toAccountId); });
        } else if (action == "e") {
            guarded(console, [&]() { editTransfer(console, id); });
        } else if (action == "d") {
            bool deleted = false;
            guarded(console, [&]() { deleted = deleteTransfer(console, id); });
            if (deleted) { return; }
        }
    }
}

void BankApp::newTransfer(Console& console) {
    console.heading("New transfer");
    services::TransferRequest request;

    request.fromAccountId = console.askId("From account id");
    const Account from = services_.accounts.get(request.fromAccountId);
    console.dim("  " + services::accountLabel(from) + " \xC2\xB7 " + text(from.type) + " \xC2\xB7 available " +
                money(from.available, from.currency));

    request.toAccountId = console.askId("To account id");
    const Account to = services_.accounts.get(request.toAccountId);
    console.dim("  " + services::accountLabel(to) + " \xC2\xB7 " + text(to.type) + " \xC2\xB7 " +
                text(to.currency));

    request.amount = console.askAmount("Amount" + (from.currency ? " in " + *from.currency : std::string()));
    request.description = console.askOptionalText("Description");

    console.blank();
    console.info("Move " + money(request.amount, from.currency) + " from " + services::accountLabel(from) +
                 " to " + services::accountLabel(to) + "?");
    if (!console.confirm("Make the transfer?")) {
        console.warning("Nothing was moved.");
        return;
    }
    const Transfer done = services_.transfers.transfer(request);
    console.success("Transfer " + number(done.id) + ": " + text(done.status) + ".");
    showRecord(console, done, "Transfer " + number(done.id));
    console.pause();
}

void BankApp::editTransfer(Console& console, Id id) {
    const Transfer current = services_.transfers.get(id);
    console.heading("Edit transfer " + idText(id) + " \xC2\xB7 Enter keeps a value");
    console.dim("Only the description: the money part of a transfer does not change.");
    Transfer changes;
    ChangeSet changeSet;
    editText(console, changeSet, "Description", current.description, changes.description);
    if (!confirmChanges(console, changeSet)) { return; }

    services_.transfers.update(id, changes);
    console.success("Transfer " + idText(id) + " updated.");
}

bool BankApp::deleteTransfer(Console& console, Id id) {
    const Transfer current = services_.transfers.get(id);
    showRecord(console, current, "Delete transfer " + idText(id));
    if (!confirmDelete(console, "transfer " + idText(id), id)) { return false; }
    services_.transfers.remove(id);
    console.success("Transfer " + idText(id) + " deleted.");
    return true;
}

} // namespace cli
} // namespace bank
