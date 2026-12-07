#include "bank/services/AccountService.hpp"

#include <cmath>

#include "bank/Enums.hpp"

namespace bank {
namespace services {

namespace {

bool isZero(const Nullable<double>& amount) { return !amount || std::fabs(*amount) < 0.005; }

std::string label(const Account& account, Id id) {
    return account.number.valueOr("account " + idText(id));
}

} // namespace

std::string accountLabel(const Account& account) {
    if (account.number) { return *account.number; }
    return account.id ? "account " + idText(*account.id) : std::string("the new account");
}

Account AccountService::open(const Account& draft) {
    Validator check;
    check.requirePresent(draft.customerId, "customer_id");
    if (draft.customerId) { check.require(*draft.customerId > 0, "customer_id", "must be a positive id"); }
    check.requirePresent(draft.type, "type");
    check.requireOneOf(draft.type, enums::accountTypes(), "type");
    check.requireOneOf(draft.status, enums::accountStatuses(), "status");
    check.requireCurrency(draft.currency, "currency");
    if (draft.creditLimit) {
        check.require(*draft.creditLimit >= 0, "credit_limit", "cannot be negative");
        check.require(draft.type && *draft.type == "credit", "credit_limit",
                      "applies to credit accounts only");
    }
    if (draft.interestRate) {
        check.require(*draft.interestRate >= 0 && *draft.interestRate <= 100, "interest_rate",
                      "must be a percentage between 0 and 100");
    }
    check.throwIfAny("the account cannot be opened");

    // What the server sets, or what only money movements may change, is not sent.
    Account clean = draft;
    clean.id = null;
    clean.createdAt = null;
    clean.updatedAt = null;
    clean.number = null;
    clean.iban = null;
    // An account opens active and empty. These are opening values, not money
    // moved: the test service leaves them unset, and then refuses transfers.
    clean.status = draft.status.valueOr("active");
    clean.balance = 0.0;
    clean.available = *draft.type == "credit" ? draft.creditLimit.valueOr(0.0) : 0.0;
    clean.openedAt = toDate(clock_());
    return gateway().create(clean);
}

Account AccountService::update(Id id, const Account& changes) {
    requirePositiveId(id, "id");
    requireSomeChange(anyPresent(changes.nickname, changes.status, changes.interestRate,
                                 changes.creditLimit, changes.customerId, changes.type,
                                 changes.currency, changes.balance, changes.available,
                                 changes.number, changes.iban, changes.openedAt));

    Validator check;
    const std::string moneyMoves = "changes only through transactions and transfers";
    check.forbid(changes.balance, "balance", moneyMoves);
    check.forbid(changes.available, "available", moneyMoves);
    check.forbid(changes.customerId, "customer_id", "cannot be changed: open a new account");
    check.forbid(changes.type, "type", "cannot be changed: open a new account");
    check.forbid(changes.currency, "currency", "cannot be changed: open a new account");
    check.forbid(changes.number, "number", "is set by the bank");
    check.forbid(changes.iban, "iban", "is set by the bank");
    check.forbid(changes.openedAt, "opened_at", "is set by the bank");
    check.requireOneOf(changes.status, enums::accountStatuses(), "status");
    check.requireAtLeast(changes.creditLimit, 0, "credit_limit");
    check.requireMoney(changes.creditLimit, "credit_limit");
    if (changes.interestRate) {
        check.require(*changes.interestRate >= 0 && *changes.interestRate <= 100, "interest_rate",
                      "must be a percentage between 0 and 100");
    }
    check.throwIfAny("the account cannot be changed");

    const Account current = gateway().get(id);
    const std::string name = label(current, id);
    if (current.status.valueOr("") == "closed") {
        throw PreconditionError("precondition", name + " is closed: it cannot change");
    }
    if (changes.creditLimit && current.type.valueOr("") != "credit") {
        throw PreconditionError("precondition", name + " is not a credit account: it has no credit limit");
    }
    if (changes.status && *changes.status == "closed" && !isZero(current.balance)) {
        throw PreconditionError("precondition",
                                name + " still has a balance: bring it to zero before closing");
    }

    Account clean;
    clean.nickname = changes.nickname;
    clean.status = changes.status;
    clean.interestRate = changes.interestRate;
    clean.creditLimit = changes.creditLimit;
    return gateway().update(id, clean);
}

Account AccountService::remove(Id id) {
    requirePositiveId(id, "id");
    const Account current = gateway().get(id);
    const std::string name = label(current, id);
    if (current.status.valueOr("") != "closed") {
        throw PreconditionError("precondition", name + " is " + current.status.valueOr("open") +
                                                    ": close it before deleting it");
    }
    ListQuery query;
    query.limit = 1;
    const Page<Card> cards = cardsOf(id, query);
    if (cards.total > 0) {
        throw ConflictError("conflict", name + " still has " + idText(cards.total) +
                                            (cards.total == 1 ? " card" : " cards") +
                                            ": delete them first");
    }
    return gateway().remove(id);
}

Page<Transaction> AccountService::transactionsOf(Id accountId, const ListQuery& query) {
    requirePositiveId(accountId, "account_id");
    ListQuery scoped = query;
    scoped.filters.push_back(Filter("account_id", idText(accountId)));
    if (!scoped.sort) { scoped.sort = std::string("-booked_at"); }
    return transactions_.list(scoped);
}

Page<Card> AccountService::cardsOf(Id accountId, const ListQuery& query) {
    requirePositiveId(accountId, "account_id");
    ListQuery scoped = query;
    scoped.filters.push_back(Filter("account_id", idText(accountId)));
    return cards_.list(scoped);
}

} // namespace services
} // namespace bank
