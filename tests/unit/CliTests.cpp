#include "Test.hpp"

#include <sstream>

#include "FakeGateway.hpp"
#include "bank/cli/BankApp.hpp"
#include "bank/cli/Console.hpp"
#include "bank/cli/Format.hpp"

using namespace bank;
using namespace bank::cli;

namespace {

/// Runs the whole client over the fake gateway with a scripted input.
std::string runScript(test::FakeGateway& gateway, const std::string& input) {
    std::istringstream in(input);
    std::ostringstream out;
    Console console(in, out, false);
    services::BankServices services(gateway);
    UiOptions options;
    options.pageSize = 5;
    BankApp(services, console, options).run();
    return out.str();
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

Customer customer(Id id, const std::string& name) {
    Customer c;
    c.id = id;
    c.name = name;
    c.email = std::string("someone@example.gr");
    return c;
}

} // namespace

// ---------------------------------------------------------------- format

BANK_TEST(Format, widthCountsCharactersNotBytes) {
    BANK_CHECK_EQUAL(displayWidth("Ελένη"), static_cast<std::size_t>(5));
    BANK_CHECK_EQUAL(displayWidth("abc"), static_cast<std::size_t>(3));
}

BANK_TEST(Format, fitAndPadKeepColumnsAligned) {
    BANK_CHECK_EQUAL(fitWidth("Παπαδοπούλου", 5), std::string("Παπα\xE2\x80\xA6"));
    BANK_CHECK_EQUAL(displayWidth(padRight("Ελένη", 8)), static_cast<std::size_t>(8));
    BANK_CHECK_EQUAL(padLeft("7", 3), std::string("  7"));
}

BANK_TEST(Format, values) {
    BANK_CHECK_EQUAL(money(Nullable<double>(1234.5), std::string("EUR")), std::string("1234.50 EUR"));
    BANK_CHECK_EQUAL(money(Nullable<double>()), std::string("-"));
    BANK_CHECK_EQUAL(shortTime(std::string("2026-12-07T17:48:41Z")), std::string("2026-12-07 17:48"));
    BANK_CHECK_EQUAL(flag(Nullable<bool>(true)), std::string("yes"));
}

BANK_TEST(Console, parsesNumbers) {
    double amount = 0;
    BANK_CHECK(parseAmount("150,75", amount));
    BANK_CHECK_EQUAL(amount, 150.75);
    BANK_CHECK(parseAmount("1e3", amount));
    BANK_CHECK(!parseAmount("12abc", amount));
    BANK_CHECK(!parseAmount("", amount));
    Id id = 0;
    BANK_CHECK(parseId("42", id));
    BANK_CHECK_EQUAL(id, Id(42));
    BANK_CHECK(!parseId("4 2", id));
}

BANK_TEST(Console, choiceByNumberOrText) {
    std::istringstream in("9\n2\nsavings\n\n");
    std::ostringstream out;
    Console console(in, out, false);
    std::vector<std::string> choices;
    choices.push_back("checking");
    choices.push_back("savings");
    BANK_CHECK_EQUAL(console.askChoice("Type", choices), std::string("savings"));  // 9 refused, then 2
    BANK_CHECK_EQUAL(console.askChoice("Type", choices), std::string("savings"));
    BANK_CHECK(console.askOptionalChoice("Type", choices).isNull());
}

BANK_TEST(Console, endOfInputIsReported) {
    std::istringstream in("");
    std::ostringstream out;
    Console console(in, out, false);
    BANK_CHECK_THROWS_AS(console.readLine("> "), InputClosed);
}

// ---------------------------------------------------------------- the app

BANK_TEST(App, browsesAndPages) {
    test::FakeGateway gateway;
    for (Id id = 1; id <= 7; ++id) { gateway.customerStore.put(customer(id, "Customer " + std::to_string(id))); }
    // Customers > Browse > next page > back > back > exit
    const std::string out = runScript(gateway, "1\n1\nn\n0\n0\n0\n");
    BANK_CHECK(contains(out, "page 1/2"));
    BANK_CHECK(contains(out, "page 2/2"));
    BANK_CHECK(contains(out, "Customer 7"));
    BANK_CHECK(contains(out, "Bye."));
}

BANK_TEST(App, endOfInputLeavesQuietly) {
    test::FakeGateway gateway;
    const std::string out = runScript(gateway, "1\n");
    BANK_CHECK(contains(out, "Bye."));
}

BANK_TEST(App, notFoundIsShownAndTheMenuReturns) {
    test::FakeGateway gateway;
    // Customers > Show a customer > id 99 > (error, Enter) > back > exit
    const std::string out = runScript(gateway, "1\n2\n99\n\n0\n0\n");
    BANK_CHECK(contains(out, "Not found: record 99 does not exist."));
    BANK_CHECK(contains(out, "Bye."));
}

BANK_TEST(App, createsACustomer) {
    test::FakeGateway gateway;
    // Customers > Create > name, email, phone, dob, segment 2 > yes > Enter > back > exit
    const std::string out = runScript(
        gateway, "1\n4\nΕλένη Παπαδοπούλου\neleni@example.gr\n\n1985-04-12\n2\ny\n\n0\n0\n");
    BANK_REQUIRE_EQUAL(gateway.customerStore.created.size(), static_cast<std::size_t>(1));
    const Customer& sent = gateway.customerStore.created[0];
    BANK_CHECK_EQUAL(sent.name.valueOr(""), std::string("Ελένη Παπαδοπούλου"));
    BANK_CHECK_EQUAL(sent.segment.valueOr(""), std::string("premium"));
    BANK_CHECK(sent.phone.isNull());
    BANK_CHECK(contains(out, "Created customer 1001."));
    BANK_CHECK(contains(out, "session: 1 write kept"));
}

BANK_TEST(App, declinedTransferSendsNothing) {
    test::FakeGateway gateway;
    gateway.accountStore.put(test::account(1, "EUR", 500));
    gateway.accountStore.put(test::account(2, "EUR", 0));
    // Transfers > Make > 1 > 2 > 10 > no description > no > back > exit
    runScript(gateway, "5\n3\n1\n2\n10\n\nn\n0\n0\n");
    BANK_CHECK(gateway.transferStore.created.empty());
}

BANK_TEST(App, refusedTransferIsExplained) {
    test::FakeGateway gateway;
    gateway.accountStore.put(test::account(1, "EUR", 5));
    gateway.accountStore.put(test::account(2, "EUR", 0));
    const std::string out = runScript(gateway, "5\n3\n1\n2\n10\n\ny\n\n0\n0\n");
    BANK_CHECK(contains(out, "Refused: insufficient funds"));
    BANK_CHECK(gateway.transferStore.created.empty());
}

// ---------------------------------------------------------------- phase 2 screens

BANK_TEST(App, editSendsOnlyWhatChanged) {
    test::FakeGateway gateway;
    gateway.customerStore.put(customer(3, "Clara Romero"));
    // Customers > Edit > 3 > name keep, email keep, phone new, rest keep > y > back > exit
    const std::string out =
        runScript(gateway, "1\n5\n3\n\n\n+30 210 1234567\n\n\n\n\n\ny\n0\n0\n");
    BANK_REQUIRE_EQUAL(gateway.customerStore.updated.size(), static_cast<std::size_t>(1));
    const Customer& sent = gateway.customerStore.updated[0].second;
    BANK_CHECK_EQUAL(sent.phone.valueOr(""), std::string("+30 210 1234567"));
    BANK_CHECK(sent.name.isNull());
    BANK_CHECK(sent.email.isNull());
    BANK_CHECK(contains(out, "Phone : -  \xE2\x86\x92  +30 210 1234567"));
}

BANK_TEST(App, editWithNoChangeSendsNothing) {
    test::FakeGateway gateway;
    gateway.customerStore.put(customer(3, "Clara Romero"));
    const std::string out = runScript(gateway, "1\n5\n3\n\n\n\n\n\n\n\n\n0\n0\n");
    BANK_CHECK(gateway.customerStore.updated.empty());
    BANK_CHECK(contains(out, "Nothing changed."));
}

BANK_TEST(App, deleteNeedsTheIdTyped) {
    test::FakeGateway gateway;
    gateway.customerStore.put(customer(3, "Clara Romero"));
    // Customers > Delete > 3 > "y" is not the id: kept
    runScript(gateway, "1\n6\n3\ny\n0\n0\n");
    BANK_CHECK(gateway.customerStore.removed.empty());
    // ... and typing 3 deletes
    runScript(gateway, "1\n6\n3\n3\n0\n0\n");
    BANK_CHECK_EQUAL(gateway.customerStore.removed.size(), static_cast<std::size_t>(1));
}

BANK_TEST(App, recordDetailActionsReachTheScreens) {
    test::FakeGateway gateway;
    Card blocked;
    blocked.id = Id(7);
    blocked.accountId = Id(2);
    blocked.status = std::string("active");
    gateway.cardStore.put(blocked);
    // Cards > Show 7 > b (block) > y > Enter (back) > back > exit
    const std::string out = runScript(gateway, "3\n2\n7\nb\ny\n\n0\n0\n");
    BANK_REQUIRE_EQUAL(gateway.cardStore.updated.size(), static_cast<std::size_t>(1));
    BANK_CHECK_EQUAL(gateway.cardStore.updated[0].second.status.valueOr(""), std::string("blocked"));
    BANK_CHECK(contains(out, "Card 7 is blocked."));
}
