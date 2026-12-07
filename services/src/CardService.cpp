#include "bank/services/CardService.hpp"

#include <cctype>
#include <cstdio>
#include <ctime>

#include "bank/Enums.hpp"

namespace bank {
namespace services {

namespace {

std::string upper(const std::string& text) {
    // ASCII only: names in other scripts are kept as they are.
    std::string out = text;
    for (std::size_t index = 0; index < out.size(); ++index) {
        const unsigned char c = static_cast<unsigned char>(out[index]);
        if (c < 0x80) { out[index] = static_cast<char>(std::toupper(c)); }
    }
    return out;
}

std::string expiryIn(std::time_t now, int years) {
    std::tm parts;
    gmtime_r(&now, &parts);
    char text[32];
    std::snprintf(text, sizeof text, "%02d/%02d", parts.tm_mon + 1, (parts.tm_year + years) % 100);
    return text;
}

/// MM/YY as a comparable number (YY*100+MM), or -1.
int expiryKey(const std::string& text) {
    if (!isCardExpiry(text)) { return -1; }
    return std::atoi(text.substr(3, 2).c_str()) * 100 + std::atoi(text.substr(0, 2).c_str());
}

std::string cardLabel(const Card& card, Id id) {
    return card.last4 ? "card ending " + *card.last4 : "card " + idText(id);
}

} // namespace

bool isCardExpiry(const std::string& text) {
    if (text.size() != 5 || text[2] != '/') { return false; }
    for (std::size_t index = 0; index < text.size(); ++index) {
        if (index != 2 && !std::isdigit(static_cast<unsigned char>(text[index]))) { return false; }
    }
    const int month = std::atoi(text.substr(0, 2).c_str());
    return month >= 1 && month <= 12;
}

Card CardService::issue(const Card& draft) {
    Validator check;
    check.requirePresent(draft.accountId, "account_id");
    check.requirePresent(draft.customerId, "customer_id");
    check.requirePresent(draft.brand, "brand");
    check.requirePresent(draft.type, "type");
    check.requireOneOf(draft.brand, enums::cardBrands(), "brand");
    check.requireOneOf(draft.type, enums::cardTypes(), "type");
    check.notBlank(draft.holderName, "holder_name");
    check.requireAtLeast(draft.dailyLimit, 0, "daily_limit");
    check.requireMoney(draft.dailyLimit, "daily_limit");
    if (draft.expires) {
        check.require(isCardExpiry(*draft.expires), "expires", "must be MM/YY");
        const int now = expiryKey(expiryIn(clock_(), 0));
        check.require(expiryKey(*draft.expires) >= now, "expires", "is in the past");
    }
    check.throwIfAny("the card cannot be issued");

    const Account account = accounts_.get(*draft.accountId);
    const std::string accountName = account.number.valueOr("account " + idText(*draft.accountId));
    if (account.customerId.valueOr(0) != *draft.customerId) {
        throw ConflictError("conflict", "customer " + idText(*draft.customerId) +
                                            " does not hold " + accountName);
    }
    if (account.status.valueOr("active") != "active") {
        throw PreconditionError("precondition",
                                accountName + " is " + *account.status + ": no new cards");
    }
    if (*draft.type == "credit" && account.type.valueOr("") != "credit") {
        throw PreconditionError("precondition",
                                "a credit card needs a credit account; " + accountName + " is " +
                                    account.type.valueOr("not one"));
    }

    Card card;
    card.accountId = draft.accountId;
    card.customerId = draft.customerId;
    card.brand = draft.brand;
    card.type = draft.type;
    card.dailyLimit = draft.dailyLimit;
    card.status = std::string("active");
    card.contactless = draft.contactless.valueOr(true);
    card.expires = draft.expires.valueOr(expiryIn(clock_(), 4));
    if (draft.holderName) {
        card.holderName = upper(*draft.holderName);
    } else {
        const Customer holder = customers_.get(*draft.customerId);
        if (holder.name) { card.holderName = upper(*holder.name); }
    }
    return gateway().create(card);
}

Card CardService::update(Id id, const Card& changes) {
    requirePositiveId(id, "id");
    requireSomeChange(anyPresent(changes.status, changes.dailyLimit, changes.contactless,
                                 changes.holderName, changes.accountId, changes.customerId,
                                 changes.brand, changes.type, changes.expires,
                                 changes.maskedNumber, changes.last4));
    Validator check;
    const std::string reissue = "cannot be changed: issue a new card";
    check.forbid(changes.accountId, "account_id", reissue);
    check.forbid(changes.customerId, "customer_id", reissue);
    check.forbid(changes.brand, "brand", reissue);
    check.forbid(changes.type, "type", reissue);
    check.forbid(changes.expires, "expires", reissue);
    check.forbid(changes.maskedNumber, "masked_number", "is set by the bank");
    check.forbid(changes.last4, "last4", "is set by the bank");
    check.requireOneOf(changes.status, enums::cardStatuses(), "status");
    check.notBlank(changes.holderName, "holder_name");
    check.requireAtLeast(changes.dailyLimit, 0, "daily_limit");
    check.requireMoney(changes.dailyLimit, "daily_limit");
    check.throwIfAny("the card cannot be changed");

    const Card current = gateway().get(id);
    const std::string was = current.status.valueOr("");
    if (changes.status && *changes.status == "active" && (was == "lost" || was == "expired")) {
        throw PreconditionError("precondition", cardLabel(current, id) + " is " + was +
                                                    ": it cannot be active again, issue a new card");
    }
    if (changes.status && *changes.status == "expired" && was != "expired") {
        throw PreconditionError("precondition", "a card expires by date, not by request");
    }

    Card clean;
    clean.status = changes.status;
    clean.dailyLimit = changes.dailyLimit;
    clean.contactless = changes.contactless;
    if (changes.holderName) { clean.holderName = upper(*changes.holderName); }
    return gateway().update(id, clean);
}

Card CardService::remove(Id id) {
    requirePositiveId(id, "id");
    const Card current = gateway().get(id);
    if (current.status.valueOr("") == "active") {
        throw PreconditionError("precondition",
                                cardLabel(current, id) + " is active: block it before deleting it");
    }
    return gateway().remove(id);
}

} // namespace services
} // namespace bank
