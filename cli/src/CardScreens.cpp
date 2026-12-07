#include "bank/cli/BankApp.hpp"

#include "Screens.hpp"
#include "bank/Enums.hpp"
#include "bank/cli/Editing.hpp"
#include "bank/cli/ListBrowser.hpp"

namespace bank {
namespace cli {

void BankApp::browseCards(Console& console) {
    ListBrowser<Card>(
        "Cards", [this](const ListQuery& q) { return services_.cards.list(q); },
        [this](Console& c, Id id) { openCard(c, id); }, options_.pageSize)
        .run(console);
}

void BankApp::openCard(Console& console, Id id) {
    for (;;) {
        const Card card = services_.cards.get(id);
        showRecord(console, card, "Card " + idText(id));
        const std::string blockLabel =
            card.status.valueOr("") == "blocked" ? "b unblock" : "b block";
        const std::string action = askAction(
            console, "a account \xC2\xB7 " + blockLabel + " \xC2\xB7 e edit \xC2\xB7 d delete");
        if (action.empty()) { return; }
        if (action == "a" && card.accountId) {
            guarded(console, [&]() { openAccount(console, *card.accountId); });
        } else if (action == "b") {
            guarded(console, [&]() { toggleCardBlock(console, id); });
        } else if (action == "e") {
            guarded(console, [&]() { editCard(console, id); });
        } else if (action == "d") {
            bool deleted = false;
            guarded(console, [&]() { deleted = deleteCard(console, id); });
            if (deleted) { return; }
        }
    }
}

void BankApp::issueCard(Console& console, const Nullable<Id>& accountId) {
    console.heading("New card");
    Card draft;
    draft.accountId = accountId ? *accountId : console.askId("Account id");
    const Account account = services_.accounts.get(*draft.accountId);
    console.dim("  " + services::accountLabel(account) + " \xC2\xB7 " + text(account.type) + " \xC2\xB7 " +
                text(account.currency) + " \xC2\xB7 customer " + number(account.customerId));
    // The card goes to whoever holds the account.
    draft.customerId = account.customerId;
    draft.brand = console.askChoice("Brand", enums::cardBrands());
    draft.type = console.askChoice("Type", enums::cardTypes());
    draft.holderName = console.askOptionalText("Name on the card (default: the customer's)");
    draft.dailyLimit = console.askOptionalAmount("Daily limit");
    draft.expires = console.askOptionalText("Expires MM/YY (default: in four years)");

    if (!console.confirm("Issue this card?")) {
        console.warning("Nothing was issued.");
        return;
    }
    const Card issued = services_.cards.issue(draft);
    console.success("Issued card " + number(issued.id) + ".");
    showRecord(console, issued, "Card " + number(issued.id));
    console.pause();
}

void BankApp::editCard(Console& console, Id id) {
    const Card current = services_.cards.get(id);
    console.heading("Edit card " + idText(id) + " \xC2\xB7 Enter keeps a value");
    Card changes;
    ChangeSet changeSet;
    editChoice(console, changeSet, "Status", enums::cardStatuses(), current.status, changes.status);
    editAmount(console, changeSet, "Daily limit", current.dailyLimit, changes.dailyLimit);
    editFlag(console, changeSet, "Contactless", current.contactless, changes.contactless);
    editText(console, changeSet, "Name on the card", current.holderName, changes.holderName);
    if (!confirmChanges(console, changeSet)) { return; }

    services_.cards.update(id, changes);
    console.success("Card " + idText(id) + " updated.");
}

void BankApp::toggleCardBlock(Console& console, Id id) {
    const Card current = services_.cards.get(id);
    const bool blocked = current.status.valueOr("") == "blocked";
    const std::string verb = blocked ? "Unblock" : "Block";
    if (!console.confirm(verb + " card " + idText(id) + " (" + text(current.maskedNumber) + ")?")) {
        return;
    }
    Card changes;
    changes.status = std::string(blocked ? "active" : "blocked");
    services_.cards.update(id, changes);
    console.success("Card " + idText(id) + " is " + *changes.status + ".");
}

bool BankApp::deleteCard(Console& console, Id id) {
    const Card current = services_.cards.get(id);
    showRecord(console, current, "Delete card " + idText(id));
    if (!confirmDelete(console, "card " + idText(id), id)) { return false; }
    services_.cards.remove(id);
    console.success("Card " + idText(id) + " deleted.");
    return true;
}

} // namespace cli
} // namespace bank
