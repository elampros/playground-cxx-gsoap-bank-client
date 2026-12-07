// Phase 2: the rules for changing and deleting records, over the fake gateway.
#include "Test.hpp"

#include <functional>

#include "FakeGateway.hpp"
#include "bank/Clock.hpp"
#include "bank/services/BankServices.hpp"

using namespace bank;
using bank::test::FakeGateway;
using bank::test::account;

namespace {

std::time_t fixedNow() {
    std::time_t when = 0;
    parseTimestamp("2026-12-07T10:00:00Z", when);
    return when;
}

/// Services whose clock always says 2026-12-07 10:00 UTC.
struct Fixture {
    FakeGateway gateway;
    services::BankServices services;
    Fixture() : services(gateway, Clock(&fixedNow)) {}
};

std::size_t fieldErrorCount(const std::function<void()>& action) {
    try {
        action();
    } catch (const ValidationError& error) {
        return error.fieldErrors().size();
    }
    return 0;
}

Customer customer(Id id, const std::string& name) {
    Customer c;
    c.id = id;
    c.name = name;
    c.email = std::string("x@example.gr");
    return c;
}

Card card(Id id, Id accountId, const std::string& status) {
    Card c;
    c.id = id;
    c.accountId = accountId;
    c.customerId = Id(5);
    c.status = status;
    return c;
}

Transaction transaction(Id id, const std::string& status) {
    Transaction t;
    t.id = id;
    t.accountId = Id(1);
    t.amount = -10.0;
    t.status = status;
    return t;
}

FxRate rate(Id id, const std::string& base, const std::string& quote, double value, double bid,
            double ask) {
    FxRate r;
    r.id = id;
    r.base = base;
    r.quote = quote;
    r.pair = base + "/" + quote;
    r.rate = value;
    r.bid = bid;
    r.ask = ask;
    return r;
}

} // namespace

// ---------------------------------------------------------------- clock

BANK_TEST(Clock, readsTheFormsWeAccept) {
    std::time_t when = 0;
    BANK_REQUIRE(parseTimestamp("2026-12-07T09:30:00Z", when));
    BANK_CHECK_EQUAL(toTimestamp(when), std::string("2026-12-07T09:30:00Z"));
    BANK_REQUIRE(parseTimestamp("2026-12-07 09:30", when));
    BANK_CHECK_EQUAL(toTimestamp(when), std::string("2026-12-07T09:30:00Z"));
    BANK_REQUIRE(parseTimestamp("2026-12-07", when));
    BANK_CHECK_EQUAL(toTimestamp(when), std::string("2026-12-07T00:00:00Z"));
    BANK_CHECK(!parseTimestamp("2026-02-30 10:00", when));
    BANK_CHECK(!parseTimestamp("2026-12-07 25:00", when));
    BANK_CHECK(!parseTimestamp("yesterday", when));
    BANK_CHECK(isIsoDate("2028-02-29"));
    BANK_CHECK(!isIsoDate("2026-02-29"));
}

// ---------------------------------------------------------------- customers

BANK_TEST(CustomerWrites, updateNeedsAChange) {
    Fixture f;
    Customer nothing;
    nothing.id = Id(3);  // server fields do not count as a change
    BANK_CHECK_THROWS_AS(f.services.customers.update(3, nothing), ValidationError);
}

BANK_TEST(CustomerWrites, updateChecksPresentFieldsOnly) {
    Fixture f;
    f.gateway.customerStore.put(customer(3, "Clara"));
    Customer changes;
    changes.name = std::string("");
    changes.email = std::string("nope");
    BANK_CHECK_EQUAL(fieldErrorCount([&]() { f.services.customers.update(3, changes); }),
                     static_cast<std::size_t>(2));

    Customer phone;
    phone.phone = std::string("+30 210 0000000");
    f.services.customers.update(3, phone);
    BANK_REQUIRE_EQUAL(f.gateway.customerStore.updated.size(), static_cast<std::size_t>(1));
    BANK_CHECK(f.gateway.customerStore.updated[0].second.name.isNull());
}

BANK_TEST(CustomerWrites, cannotDeleteWhileHoldingAccounts) {
    Fixture f;
    f.gateway.customerStore.put(customer(3, "Clara"));
    f.gateway.accountStore.put(account(9, "EUR", 0));
    BANK_CHECK_THROWS_AS(f.services.customers.remove(3), ConflictError);
    BANK_CHECK(f.gateway.customerStore.removed.empty());
}

BANK_TEST(CustomerWrites, deletesWithoutAccounts) {
    Fixture f;
    f.gateway.customerStore.put(customer(3, "Clara"));
    f.services.customers.remove(3);
    BANK_CHECK_EQUAL(f.gateway.customerStore.removed.size(), static_cast<std::size_t>(1));
}

// ---------------------------------------------------------------- accounts

BANK_TEST(AccountWrites, opensActiveEmptyAndToday) {
    Fixture f;
    Account draft;
    draft.customerId = Id(3);
    draft.type = std::string("credit");
    draft.creditLimit = 2000.0;
    f.services.accounts.open(draft);
    BANK_REQUIRE_EQUAL(f.gateway.accountStore.created.size(), static_cast<std::size_t>(1));
    const Account& sent = f.gateway.accountStore.created[0];
    BANK_CHECK_EQUAL(sent.status.valueOr(""), std::string("active"));
    BANK_CHECK_EQUAL(sent.balance.valueOr(-1), 0.0);
    BANK_CHECK_EQUAL(sent.available.valueOr(-1), 2000.0);  // credit left
    BANK_CHECK_EQUAL(sent.openedAt.valueOr(""), std::string("2026-12-07"));
}

BANK_TEST(AccountWrites, moneyDoesNotChangeByEditing) {
    Fixture f;
    f.gateway.accountStore.put(account(2, "EUR", 100));
    Account changes;
    changes.balance = 1e6;
    changes.currency = std::string("USD");
    BANK_CHECK_EQUAL(fieldErrorCount([&]() { f.services.accounts.update(2, changes); }),
                     static_cast<std::size_t>(2));
    BANK_CHECK(f.gateway.accountStore.updated.empty());
}

BANK_TEST(AccountWrites, closesOnlyAtZero) {
    Fixture f;
    f.gateway.accountStore.put(account(2, "EUR", 100));
    Account close;
    close.status = std::string("closed");
    BANK_CHECK_THROWS_AS(f.services.accounts.update(2, close), PreconditionError);

    f.gateway.accountStore.put(account(3, "EUR", 0));
    f.services.accounts.update(3, close);
    BANK_REQUIRE_EQUAL(f.gateway.accountStore.updated.size(), static_cast<std::size_t>(1));
    BANK_CHECK_EQUAL(f.gateway.accountStore.updated[0].second.status.valueOr(""), std::string("closed"));
}

BANK_TEST(AccountWrites, closedAccountsDoNotChange) {
    Fixture f;
    f.gateway.accountStore.put(account(2, "EUR", 0, "closed"));
    Account changes;
    changes.nickname = std::string("again");
    BANK_CHECK_THROWS_AS(f.services.accounts.update(2, changes), PreconditionError);
}

BANK_TEST(AccountWrites, creditLimitOnlyOnCredit) {
    Fixture f;
    Account checking = account(2, "EUR", 0);
    checking.type = std::string("checking");
    f.gateway.accountStore.put(checking);
    Account changes;
    changes.creditLimit = 500.0;
    BANK_CHECK_THROWS_AS(f.services.accounts.update(2, changes), PreconditionError);
}

BANK_TEST(AccountWrites, deleteNeedsClosedAndNoCards) {
    Fixture f;
    f.gateway.accountStore.put(account(2, "EUR", 0));
    BANK_CHECK_THROWS_AS(f.services.accounts.remove(2), PreconditionError);

    f.gateway.accountStore.put(account(2, "EUR", 0, "closed"));
    f.gateway.cardStore.put(card(7, 2, "blocked"));
    BANK_CHECK_THROWS_AS(f.services.accounts.remove(2), ConflictError);

    f.gateway.cardStore.remove(7);
    f.services.accounts.remove(2);
    BANK_CHECK_EQUAL(f.gateway.accountStore.removed.size(), static_cast<std::size_t>(1));
}

// ---------------------------------------------------------------- cards

BANK_TEST(CardWrites, issueFillsTheDefaults) {
    Fixture f;
    Account a = account(2, "EUR", 0);
    a.customerId = Id(5);
    a.type = std::string("checking");
    f.gateway.accountStore.put(a);
    f.gateway.customerStore.put(customer(5, "Max Jones"));

    Card draft;
    draft.accountId = Id(2);
    draft.customerId = Id(5);
    draft.brand = std::string("visa");
    draft.type = std::string("debit");
    f.services.cards.issue(draft);

    BANK_REQUIRE_EQUAL(f.gateway.cardStore.created.size(), static_cast<std::size_t>(1));
    const Card& sent = f.gateway.cardStore.created[0];
    BANK_CHECK_EQUAL(sent.holderName.valueOr(""), std::string("MAX JONES"));
    BANK_CHECK_EQUAL(sent.expires.valueOr(""), std::string("12/30"));
    BANK_CHECK_EQUAL(sent.status.valueOr(""), std::string("active"));
    BANK_CHECK(sent.contactless.valueOr(false));
}

BANK_TEST(CardWrites, issueChecksOwnershipAndAccount) {
    Fixture f;
    Account a = account(2, "EUR", 0);
    a.customerId = Id(5);
    a.type = std::string("checking");
    f.gateway.accountStore.put(a);

    Card draft;
    draft.accountId = Id(2);
    draft.customerId = Id(6);
    draft.brand = std::string("visa");
    draft.type = std::string("debit");
    BANK_CHECK_THROWS_AS(f.services.cards.issue(draft), ConflictError);

    draft.customerId = Id(5);
    draft.type = std::string("credit");
    BANK_CHECK_THROWS_AS(f.services.cards.issue(draft), PreconditionError);

    draft.type = std::string("debit");
    draft.expires = std::string("01/24");
    BANK_CHECK_THROWS_AS(f.services.cards.issue(draft), ValidationError);
    BANK_CHECK(f.gateway.cardStore.created.empty());
}

BANK_TEST(CardWrites, lostCardsStayLost) {
    Fixture f;
    f.gateway.cardStore.put(card(7, 2, "lost"));
    Card changes;
    changes.status = std::string("active");
    BANK_CHECK_THROWS_AS(f.services.cards.update(7, changes), PreconditionError);
    Card brand;
    brand.brand = std::string("amex");
    BANK_CHECK_THROWS_AS(f.services.cards.update(7, brand), ValidationError);
}

BANK_TEST(CardWrites, blockBeforeDelete) {
    Fixture f;
    f.gateway.cardStore.put(card(7, 2, "active"));
    BANK_CHECK_THROWS_AS(f.services.cards.remove(7), PreconditionError);
    f.gateway.cardStore.put(card(7, 2, "blocked"));
    f.services.cards.remove(7);
    BANK_CHECK_EQUAL(f.gateway.cardStore.removed.size(), static_cast<std::size_t>(1));
}

// ---------------------------------------------------------------- transactions

BANK_TEST(TransactionWrites, recordFillsTheDefaults) {
    Fixture f;
    f.gateway.accountStore.put(account(1, "GBP", 100));
    Transaction draft;
    draft.accountId = Id(1);
    draft.type = std::string("card");
    draft.amount = -4.2;
    f.services.transactions.record(draft);
    BANK_REQUIRE_EQUAL(f.gateway.transactionStore.created.size(), static_cast<std::size_t>(1));
    const Transaction& sent = f.gateway.transactionStore.created[0];
    BANK_CHECK_EQUAL(sent.currency.valueOr(""), std::string("GBP"));
    BANK_CHECK_EQUAL(sent.bookedAt.valueOr(""), std::string("2026-12-07T10:00:00Z"));
    BANK_CHECK_EQUAL(sent.status.valueOr(""), std::string("posted"));
}

BANK_TEST(TransactionWrites, recordChecks) {
    Fixture f;
    f.gateway.accountStore.put(account(1, "GBP", 100));
    f.gateway.cardStore.put(card(7, 2, "active"));
    Transaction draft;
    draft.accountId = Id(1);
    draft.type = std::string("card");
    draft.amount = 0.0;
    draft.bookedAt = std::string("tomorrow");
    BANK_CHECK_EQUAL(fieldErrorCount([&]() { f.services.transactions.record(draft); }),
                     static_cast<std::size_t>(2));

    draft.amount = -1.0;
    draft.bookedAt = null;
    draft.currency = std::string("EUR");
    BANK_CHECK_THROWS_AS(f.services.transactions.record(draft), PreconditionError);

    draft.currency = null;
    draft.cardId = Id(7);  // a card on account 2
    BANK_CHECK_THROWS_AS(f.services.transactions.record(draft), ConflictError);
}

BANK_TEST(TransactionWrites, historyIsNotEdited) {
    Fixture f;
    f.gateway.transactionStore.put(transaction(9, "posted"));
    Transaction changes;
    changes.amount = 5.0;
    BANK_CHECK_THROWS_AS(f.services.transactions.update(9, changes), ValidationError);
    Transaction text;
    text.description = std::string("Καφές");
    f.services.transactions.update(9, text);
    BANK_CHECK_EQUAL(f.gateway.transactionStore.updated.size(), static_cast<std::size_t>(1));
}

BANK_TEST(TransactionWrites, reverseAndDelete) {
    Fixture f;
    f.gateway.transactionStore.put(transaction(9, "posted"));
    BANK_CHECK_THROWS_AS(f.services.transactions.remove(9), ConflictError);
    f.services.transactions.reverse(9);
    BANK_REQUIRE_EQUAL(f.gateway.transactionStore.updated.size(), static_cast<std::size_t>(1));
    BANK_CHECK_EQUAL(f.gateway.transactionStore.updated[0].second.status.valueOr(""),
                     std::string("reversed"));

    f.gateway.transactionStore.put(transaction(10, "pending"));
    BANK_CHECK_THROWS_AS(f.services.transactions.reverse(10), PreconditionError);
    f.services.transactions.remove(10);
    BANK_CHECK_EQUAL(f.gateway.transactionStore.removed.size(), static_cast<std::size_t>(1));
}

// ---------------------------------------------------------------- transfers

BANK_TEST(TransferWrites, onlyTheDescriptionChanges) {
    Fixture f;
    Transfer t;
    t.id = Id(4);
    t.status = std::string("completed");
    f.gateway.transferStore.put(t);
    Transfer amount;
    amount.amount = 1.0;
    BANK_CHECK_THROWS_AS(f.services.transfers.update(4, amount), ValidationError);
    Transfer description;
    description.description = std::string("Ενοίκιο");
    f.services.transfers.update(4, description);
    BANK_CHECK_EQUAL(f.gateway.transferStore.updated.size(), static_cast<std::size_t>(1));
}

BANK_TEST(TransferWrites, completedTransfersStay) {
    Fixture f;
    Transfer t;
    t.id = Id(4);
    t.status = std::string("completed");
    f.gateway.transferStore.put(t);
    BANK_CHECK_THROWS_AS(f.services.transfers.remove(4), ConflictError);
    t.status = std::string("failed");
    f.gateway.transferStore.put(t);
    f.services.transfers.remove(4);
    BANK_CHECK_EQUAL(f.gateway.transferStore.removed.size(), static_cast<std::size_t>(1));
}

// ---------------------------------------------------------------- fx

BANK_TEST(FxWrites, quoteNormalisesAndStamps) {
    Fixture f;
    FxRate draft;
    draft.base = std::string("eur");
    draft.quote = std::string("jpy");
    draft.rate = 162.5;
    f.services.fxRates.quote(draft);
    BANK_REQUIRE_EQUAL(f.gateway.fxStore.created.size(), static_cast<std::size_t>(1));
    const FxRate& sent = f.gateway.fxStore.created[0];
    BANK_CHECK_EQUAL(sent.pair.valueOr(""), std::string("EUR/JPY"));
    BANK_CHECK_EQUAL(sent.asOf.valueOr(""), std::string("2026-12-07T10:00:00Z"));
}

BANK_TEST(FxWrites, quoteRefusesDuplicatesAndBadSpreads) {
    Fixture f;
    f.gateway.fxStore.put(rate(1, "USD", "EUR", 0.92, 0.91, 0.93));
    FxRate draft;
    draft.base = std::string("USD");
    draft.quote = std::string("EUR");
    draft.rate = 0.9;
    BANK_CHECK_THROWS_AS(f.services.fxRates.quote(draft), ConflictError);

    draft.quote = std::string("CHF");
    draft.bid = 0.95;
    draft.ask = 0.94;
    BANK_CHECK_THROWS_AS(f.services.fxRates.quote(draft), ValidationError);
}

BANK_TEST(FxWrites, updateKeepsTheSpreadAndStamps) {
    Fixture f;
    f.gateway.fxStore.put(rate(1, "USD", "EUR", 0.92, 0.91, 0.93));
    FxRate tooHigh;
    tooHigh.rate = 0.99;  // above the current ask
    BANK_CHECK_THROWS_AS(f.services.fxRates.update(1, tooHigh), ValidationError);

    FxRate move;
    move.rate = 0.95;
    move.bid = 0.94;
    move.ask = 0.96;
    f.services.fxRates.update(1, move);
    BANK_REQUIRE_EQUAL(f.gateway.fxStore.updated.size(), static_cast<std::size_t>(1));
    BANK_CHECK_EQUAL(f.gateway.fxStore.updated[0].second.asOf.valueOr(""),
                     std::string("2026-12-07T10:00:00Z"));

    FxRate pair;
    pair.base = std::string("GBP");
    BANK_CHECK_THROWS_AS(f.services.fxRates.update(1, pair), ValidationError);
}
