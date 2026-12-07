#include "bank/services/AccountService.hpp"

#include <cctype>
#include <sstream>

#include "bank/Enums.hpp"

namespace bank {
namespace services {

namespace {

bool isCurrencyCode(const std::string& text) {
    if (text.size() != 3) { return false; }
    for (std::size_t index = 0; index < text.size(); ++index) {
        if (!std::isupper(static_cast<unsigned char>(text[index]))) { return false; }
    }
    return true;
}

std::string toText(Id id) {
    std::ostringstream out;
    out << id;
    return out.str();
}

} // namespace

Account AccountService::open(const Account& draft) {
    Validator check;
    check.requirePresent(draft.customerId, "customer_id");
    if (draft.customerId) { check.require(*draft.customerId > 0, "customer_id", "must be a positive id"); }
    check.requirePresent(draft.type, "type");
    check.requireOneOf(draft.type, enums::accountTypes(), "type");
    check.requireOneOf(draft.status, enums::accountStatuses(), "status");
    if (draft.currency) {
        check.require(isCurrencyCode(*draft.currency), "currency",
                      "must be a three letter ISO code such as EUR");
    }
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
    clean.balance = null;
    clean.available = null;
    return gateway().create(clean);
}

Page<Transaction> AccountService::transactionsOf(Id accountId, const ListQuery& query) {
    requirePositiveId(accountId, "account_id");
    ListQuery scoped = query;
    scoped.filters.push_back(Filter("account_id", toText(accountId)));
    if (!scoped.sort) { scoped.sort = std::string("-booked_at"); }
    return transactions_.list(scoped);
}

Page<Card> AccountService::cardsOf(Id accountId, const ListQuery& query) {
    requirePositiveId(accountId, "account_id");
    ListQuery scoped = query;
    scoped.filters.push_back(Filter("account_id", toText(accountId)));
    return cards_.list(scoped);
}

} // namespace services
} // namespace bank
