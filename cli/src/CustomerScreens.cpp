#include "bank/cli/BankApp.hpp"

#include "Screens.hpp"
#include "bank/Enums.hpp"
#include "bank/cli/Editing.hpp"
#include "bank/cli/ListBrowser.hpp"

namespace bank {
namespace cli {

void BankApp::browseCustomers(Console& console) {
    ListBrowser<Customer>(
        "Customers", [this](const ListQuery& q) { return services_.customers.list(q); },
        [this](Console& c, Id id) { openCustomer(c, id); }, options_.pageSize)
        .run(console);
}

void BankApp::openCustomer(Console& console, Id id) {
    for (;;) {
        const Customer customer = services_.customers.get(id);
        showRecord(console, customer, "Customer " + idText(id));
        const std::string action = askAction(console, "a accounts \xC2\xB7 e edit \xC2\xB7 d delete");
        if (action.empty()) { return; }
        if (action == "a") {
            guarded(console, [&]() { accountsOfCustomer(console, id); });
        } else if (action == "e") {
            guarded(console, [&]() { editCustomer(console, id); });
        } else if (action == "d") {
            bool deleted = false;
            guarded(console, [&]() { deleted = deleteCustomer(console, id); });
            if (deleted) { return; }
        }
    }
}

void BankApp::accountsOfCustomer(Console& console, Id customerId) {
    const Customer customer = services_.customers.get(customerId);
    ListBrowser<Account>(
        "Accounts of " + customer.name.valueOr("customer " + idText(customerId)),
        [this, customerId](const ListQuery& q) { return services_.customers.accountsOf(customerId, q); },
        [this](Console& c, Id id) { openAccount(c, id); }, options_.pageSize)
        .run(console);
}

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

void BankApp::editCustomer(Console& console, Id id) {
    const Customer current = services_.customers.get(id);
    console.heading("Edit customer " + idText(id) + " \xC2\xB7 Enter keeps a value");
    Customer changes;
    ChangeSet changeSet;
    editText(console, changeSet, "Name", current.name, changes.name);
    editText(console, changeSet, "Email", current.email, changes.email);
    editText(console, changeSet, "Phone", current.phone, changes.phone);
    editText(console, changeSet, "Date of birth", current.dateOfBirth, changes.dateOfBirth);
    editText(console, changeSet, "Address (JSON)", current.address, changes.address);
    editChoice(console, changeSet, "Segment", enums::customerSegments(), current.segment, changes.segment);
    editChoice(console, changeSet, "KYC status", enums::customerKycStatuses(), current.kycStatus,
               changes.kycStatus);
    editWhole(console, changeSet, "Risk score", current.riskScore, changes.riskScore);
    if (!confirmChanges(console, changeSet)) { return; }

    services_.customers.update(id, changes);
    console.success("Customer " + idText(id) + " updated.");
}

bool BankApp::deleteCustomer(Console& console, Id id) {
    const Customer current = services_.customers.get(id);
    showRecord(console, current, "Delete customer " + idText(id));
    if (!confirmDelete(console, current.name.valueOr("this customer"), id)) { return false; }
    services_.customers.remove(id);
    console.success("Customer " + idText(id) + " deleted.");
    return true;
}

} // namespace cli
} // namespace bank
