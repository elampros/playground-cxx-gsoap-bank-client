#include "Test.hpp"

#include <functional>

#include "FakeGateway.hpp"
#include "bank/services/BankServices.hpp"

using namespace bank;
using bank::test::FakeGateway;
using bank::test::account;

namespace {

bool hasFilter(const ListQuery& query, const std::string& field, const std::string& value) {
    for (std::size_t i = 0; i < query.filters.size(); ++i) {
        if (query.filters[i].field == field && query.filters[i].value.valueOr("") == value) {
            return true;
        }
    }
    return false;
}

std::size_t fieldErrorCount(const std::function<void()>& action) {
    try {
        action();
    } catch (const ValidationError& error) {
        return error.fieldErrors().size();
    }
    return 0;
}

} // namespace

// ---------------------------------------------------------------- catalog

BANK_TEST(Catalog, rejectsBadPaging) {
    FakeGateway gateway;
    services::BankServices services(gateway);
    ListQuery query;
    query.limit = 0;
    BANK_CHECK_THROWS_AS(services.customers.list(query), ValidationError);
    query.limit = 101;
    BANK_CHECK_THROWS_AS(services.customers.list(query), ValidationError);
    query.limit = 10;
    query.page = 0;
    BANK_CHECK_THROWS_AS(services.customers.list(query), ValidationError);
    BANK_CHECK_EQUAL(gateway.customerStore.listCalls, 0);
}

BANK_TEST(Catalog, rejectsNonPositiveIds) {
    FakeGateway gateway;
    services::BankServices services(gateway);
    BANK_CHECK_THROWS_AS(services.cards.get(0), ValidationError);
    BANK_CHECK_THROWS_AS(services.cards.get(-3), ValidationError);
}

// ---------------------------------------------------------------- customers

BANK_TEST(Customers, createRequiresNameAndEmail) {
    FakeGateway gateway;
    services::BankServices services(gateway);
    Customer draft;
    BANK_CHECK_EQUAL(fieldErrorCount([&]() { services.customers.create(draft); }),
                     static_cast<std::size_t>(2));
    BANK_CHECK(gateway.customerStore.created.empty());
}

BANK_TEST(Customers, createChecksFormats) {
    FakeGateway gateway;
    services::BankServices services(gateway);
    Customer draft;
    draft.name = std::string("Νίκος");
    draft.email = std::string("not-an-email");
    draft.dateOfBirth = std::string("12/04/1985");
    draft.segment = std::string("vip");
    BANK_CHECK_EQUAL(fieldErrorCount([&]() { services.customers.create(draft); }),
                     static_cast<std::size_t>(3));
}

BANK_TEST(Customers, createDropsServerFields) {
    FakeGateway gateway;
    services::BankServices services(gateway);
    Customer draft;
    draft.id = Id(55);
    draft.createdAt = std::string("2020-01-01T00:00:00Z");
    draft.name = std::string("Νίκος");
    draft.email = std::string("nikos@example.gr");
    const Customer created = services.customers.create(draft);
    BANK_REQUIRE_EQUAL(gateway.customerStore.created.size(), static_cast<std::size_t>(1));
    BANK_CHECK(gateway.customerStore.created[0].id.isNull());
    BANK_CHECK(gateway.customerStore.created[0].createdAt.isNull());
    BANK_CHECK(created.id.hasValue());
}

BANK_TEST(Customers, accountsOfFiltersByCustomer) {
    FakeGateway gateway;
    services::BankServices services(gateway);
    services.customers.accountsOf(42);
    BANK_CHECK(hasFilter(gateway.accountStore.lastQuery, "customer_id", "42"));
}

// ---------------------------------------------------------------- accounts

BANK_TEST(Accounts, transactionsAreScopedAndNewestFirst) {
    FakeGateway gateway;
    services::BankServices services(gateway);
    ListQuery query;
    query.page = 2;
    services.accounts.transactionsOf(7, query);
    const ListQuery& sent = gateway.transactionStore.lastQuery;
    BANK_CHECK(hasFilter(sent, "account_id", "7"));
    BANK_CHECK_EQUAL(sent.sort.valueOr(""), std::string("-booked_at"));
    BANK_CHECK_EQUAL(sent.page.valueOr(0), 2);
}

BANK_TEST(Accounts, explicitSortIsKept) {
    FakeGateway gateway;
    services::BankServices services(gateway);
    ListQuery query;
    query.sort = std::string("amount");
    services.accounts.transactionsOf(7, query);
    BANK_CHECK_EQUAL(gateway.transactionStore.lastQuery.sort.valueOr(""), std::string("amount"));
}

BANK_TEST(Accounts, openValidates) {
    FakeGateway gateway;
    services::BankServices services(gateway);
    Account draft;
    draft.currency = std::string("eur");
    // customer_id missing, type missing, currency lowercase
    BANK_CHECK_EQUAL(fieldErrorCount([&]() { services.accounts.open(draft); }),
                     static_cast<std::size_t>(3));

    draft.customerId = Id(3);
    draft.type = std::string("savings");
    draft.currency = std::string("EUR");
    draft.creditLimit = 1000.0;  // only for credit accounts
    BANK_CHECK_EQUAL(fieldErrorCount([&]() { services.accounts.open(draft); }),
                     static_cast<std::size_t>(1));
}

BANK_TEST(Accounts, openDoesNotSendBalances) {
    FakeGateway gateway;
    services::BankServices services(gateway);
    Account draft;
    draft.customerId = Id(3);
    draft.type = std::string("checking");
    draft.balance = 1e6;
    draft.iban = std::string("GR00");
    services.accounts.open(draft);
    BANK_REQUIRE_EQUAL(gateway.accountStore.created.size(), static_cast<std::size_t>(1));
    // An account opens empty, whatever the draft says.
    BANK_CHECK_EQUAL(gateway.accountStore.created[0].balance.valueOr(-1), 0.0);
    BANK_CHECK(gateway.accountStore.created[0].iban.isNull());
}

// ---------------------------------------------------------------- transfers

BANK_TEST(Transfers, requestIsChecked) {
    FakeGateway gateway;
    services::BankServices services(gateway);
    services::TransferRequest request;
    request.fromAccountId = 1;
    request.toAccountId = 1;
    request.amount = 10.005;
    BANK_CHECK_EQUAL(fieldErrorCount([&]() { services.transfers.transfer(request); }),
                     static_cast<std::size_t>(2));
}

BANK_TEST(Transfers, refusesDifferentCurrencies) {
    FakeGateway gateway;
    gateway.accountStore.put(account(1, "EUR", 500));
    gateway.accountStore.put(account(2, "USD", 0));
    services::BankServices services(gateway);
    services::TransferRequest request;
    request.fromAccountId = 1;
    request.toAccountId = 2;
    request.amount = 10;
    BANK_CHECK_THROWS_AS(services.transfers.transfer(request), PreconditionError);
    BANK_CHECK(gateway.transferStore.created.empty());
}

BANK_TEST(Transfers, refusesInsufficientFunds) {
    FakeGateway gateway;
    gateway.accountStore.put(account(1, "EUR", 50));
    gateway.accountStore.put(account(2, "EUR", 0));
    services::BankServices services(gateway);
    services::TransferRequest request;
    request.fromAccountId = 1;
    request.toAccountId = 2;
    request.amount = 50.01;
    BANK_CHECK_THROWS_AS(services.transfers.transfer(request), PreconditionError);
}

BANK_TEST(Transfers, refusesFrozenAccounts) {
    FakeGateway gateway;
    gateway.accountStore.put(account(1, "EUR", 500));
    gateway.accountStore.put(account(2, "EUR", 0, "frozen"));
    services::BankServices services(gateway);
    services::TransferRequest request;
    request.fromAccountId = 1;
    request.toAccountId = 2;
    request.amount = 5;
    BANK_CHECK_THROWS_AS(services.transfers.transfer(request), PreconditionError);
}

BANK_TEST(Transfers, missingAccountIsNotFound) {
    FakeGateway gateway;
    gateway.accountStore.put(account(1, "EUR", 500));
    services::BankServices services(gateway);
    services::TransferRequest request;
    request.fromAccountId = 1;
    request.toAccountId = 99;
    request.amount = 5;
    BANK_CHECK_THROWS_AS(services.transfers.transfer(request), NotFoundError);
}

BANK_TEST(Transfers, sendsWhatWasAsked) {
    FakeGateway gateway;
    gateway.accountStore.put(account(1, "EUR", 500));
    gateway.accountStore.put(account(2, "EUR", 0));
    services::BankServices services(gateway);
    services::TransferRequest request;
    request.fromAccountId = 1;
    request.toAccountId = 2;
    request.amount = 150.75;
    request.description = std::string("Ενοίκιο");
    services.transfers.transfer(request);
    BANK_REQUIRE_EQUAL(gateway.transferStore.created.size(), static_cast<std::size_t>(1));
    const Transfer& sent = gateway.transferStore.created[0];
    BANK_CHECK_EQUAL(sent.fromAccountId.valueOr(0), Id(1));
    BANK_CHECK_EQUAL(sent.toAccountId.valueOr(0), Id(2));
    BANK_CHECK_EQUAL(sent.amount.valueOr(0), 150.75);
    BANK_CHECK_EQUAL(sent.description.valueOr(""), std::string("Ενοίκιο"));
}

// ---------------------------------------------------------------- fx

namespace {

FxRate rate(Id id, const std::string& base, const std::string& quote, double value) {
    FxRate r;
    r.id = id;
    r.base = base;
    r.quote = quote;
    r.pair = base + "/" + quote;
    r.rate = value;
    return r;
}

} // namespace

BANK_TEST(Fx, sameCurrencyNeedsNoRate) {
    FakeGateway gateway;
    services::BankServices services(gateway);
    const services::Conversion c = services.fxRates.convert(12.5, "eur", "EUR");
    BANK_CHECK_EQUAL(c.result, 12.5);
    BANK_CHECK_EQUAL(gateway.fxStore.listCalls, 0);
}

BANK_TEST(Fx, directQuote) {
    FakeGateway gateway;
    gateway.fxStore.put(rate(1, "USD", "EUR", 0.92));
    services::BankServices services(gateway);
    const services::Conversion c = services.fxRates.convert(100, "usd", "eur");
    BANK_CHECK(!c.inverted);
    BANK_CHECK(c.result > 91.999 && c.result < 92.001);
    BANK_CHECK(hasFilter(gateway.fxStore.lastQuery, "base", "USD"));
}

BANK_TEST(Fx, invertedQuote) {
    FakeGateway gateway;
    gateway.fxStore.put(rate(1, "USD", "EUR", 0.8));
    services::BankServices services(gateway);
    // The fake ignores filters, so the first lookup (EUR/USD) sees USD/EUR and
    // must reject it by base/quote; the second finds it and inverts.
    const services::Conversion c = services.fxRates.convert(80, "EUR", "USD");
    BANK_CHECK(c.inverted);
    BANK_CHECK(c.result > 99.999 && c.result < 100.001);
}

BANK_TEST(Fx, unknownPair) {
    FakeGateway gateway;
    services::BankServices services(gateway);
    BANK_CHECK_THROWS_AS(services.fxRates.convert(1, "EUR", "JPY"), NotFoundError);
    BANK_CHECK_THROWS_AS(services.fxRates.convert(1, "EURO", "JPY"), ValidationError);
}
