#include "bank/services/TransactionService.hpp"

#include <ctime>

#include "bank/Enums.hpp"

namespace bank {
namespace services {

namespace {

std::string label(const Transaction& transaction, Id id) {
    return transaction.reference ? "transaction " + *transaction.reference
                                 : "transaction " + idText(id);
}

} // namespace

Transaction TransactionService::record(const Transaction& draft) {
    Validator check;
    check.requirePresent(draft.accountId, "account_id");
    check.requirePresent(draft.amount, "amount");
    check.requirePresent(draft.type, "type");
    if (draft.amount) { check.require(*draft.amount != 0, "amount", "cannot be zero"); }
    check.requireMoney(draft.amount, "amount");
    check.requireOneOf(draft.type, enums::transactionTypes(), "type");
    check.requireOneOf(draft.category, enums::transactionCategories(), "category");
    check.requireCurrency(draft.currency, "currency");
    check.requireTimestamp(draft.bookedAt, "booked_at");
    check.requireIsoDate(draft.valueDate, "value_date");
    if (draft.status) {
        check.require(*draft.status == "posted" || *draft.status == "pending", "status",
                      "must be posted or pending");
    }
    check.throwIfAny("the transaction cannot be recorded");

    const Account account = accounts_.get(*draft.accountId);
    const std::string accountName = account.number.valueOr("account " + idText(*draft.accountId));
    if (account.status.valueOr("active") != "active") {
        throw PreconditionError("precondition", accountName + " is " + *account.status +
                                                    ": no new transactions");
    }
    if (draft.currency && account.currency && *draft.currency != *account.currency) {
        throw PreconditionError("precondition", accountName + " holds " + *account.currency +
                                                    ", not " + *draft.currency);
    }
    if (draft.cardId) {
        const Card card = cards_.get(*draft.cardId);
        if (card.accountId.valueOr(0) != *draft.accountId) {
            throw ConflictError("conflict",
                                "card " + idText(*draft.cardId) + " is not on " + accountName);
        }
    }

    Transaction clean;
    clean.accountId = draft.accountId;
    clean.type = draft.type;
    clean.amount = draft.amount;
    clean.currency = draft.currency ? draft.currency : account.currency;
    clean.description = draft.description;
    clean.merchant = draft.merchant;
    clean.category = draft.category;
    clean.status = draft.status.valueOr("posted");
    clean.cardId = draft.cardId;
    clean.counterparty = draft.counterparty;
    clean.valueDate = draft.valueDate;
    std::time_t booked = clock_();
    if (draft.bookedAt) { parseTimestamp(*draft.bookedAt, booked); }
    clean.bookedAt = toTimestamp(booked);
    return gateway().create(clean);
}

Transaction TransactionService::update(Id id, const Transaction& changes) {
    requirePositiveId(id, "id");
    requireSomeChange(anyPresent(changes.description, changes.merchant, changes.category,
                                 changes.accountId, changes.type, changes.amount, changes.currency,
                                 changes.status, changes.cardId, changes.bookedAt,
                                 changes.valueDate, changes.reference, changes.balanceAfter,
                                 changes.counterparty));
    Validator check;
    const std::string history = "is history: reverse the transaction instead";
    check.forbid(changes.accountId, "account_id", history);
    check.forbid(changes.type, "type", history);
    check.forbid(changes.amount, "amount", history);
    check.forbid(changes.currency, "currency", history);
    check.forbid(changes.cardId, "card_id", history);
    check.forbid(changes.bookedAt, "booked_at", history);
    check.forbid(changes.valueDate, "value_date", history);
    check.forbid(changes.counterparty, "counterparty", history);
    check.forbid(changes.status, "status", "changes by reversing the transaction");
    check.forbid(changes.reference, "reference", "is set by the bank");
    check.forbid(changes.balanceAfter, "balance_after", "is set by the bank");
    check.requireOneOf(changes.category, enums::transactionCategories(), "category");
    check.throwIfAny("the transaction cannot be changed");

    gateway().get(id);  // NotFoundError before an update the service would accept anyway

    Transaction clean;
    clean.description = changes.description;
    clean.merchant = changes.merchant;
    clean.category = changes.category;
    return gateway().update(id, clean);
}

Transaction TransactionService::reverse(Id id) {
    requirePositiveId(id, "id");
    const Transaction current = gateway().get(id);
    const std::string status = current.status.valueOr("");
    if (status == "reversed") {
        throw PreconditionError("precondition", label(current, id) + " is already reversed");
    }
    if (status != "posted") {
        throw PreconditionError("precondition", label(current, id) + " is " + status +
                                                    ": only posted transactions are reversed; "
                                                    "delete a pending one");
    }
    Transaction change;
    change.status = std::string("reversed");
    return gateway().update(id, change);
}

Transaction TransactionService::remove(Id id) {
    requirePositiveId(id, "id");
    const Transaction current = gateway().get(id);
    const std::string status = current.status.valueOr("");
    if (status == "reversed") {
        throw ConflictError("conflict", label(current, id) + " is reversed: it stays on record");
    }
    if (status != "pending") {
        throw ConflictError("conflict", label(current, id) + " is " +
                                            (status.empty() ? std::string("booked") : status) +
                                            ": it is history, reverse it instead");
    }
    return gateway().remove(id);
}

} // namespace services
} // namespace bank
