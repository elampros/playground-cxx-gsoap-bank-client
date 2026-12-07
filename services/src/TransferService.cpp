#include "bank/services/TransferService.hpp"

#include <cmath>
#include <iomanip>
#include <sstream>

namespace bank {
namespace services {

namespace {

bool hasAtMostTwoDecimals(double amount) {
    const double cents = amount * 100.0;
    return std::fabs(cents - std::floor(cents + 0.5)) < 1e-6;
}

std::string money(double amount, const std::string& currency) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2) << amount << " " << currency;
    return out.str();
}

[[noreturn]] void refuse(const std::string& message) {
    throw PreconditionError("precondition", message);
}

} // namespace

Transfer TransferService::transfer(const TransferRequest& request) {
    Validator check;
    check.require(request.fromAccountId > 0, "from_account_id", "must be a positive id");
    check.require(request.toAccountId > 0, "to_account_id", "must be a positive id");
    check.require(request.fromAccountId != request.toAccountId, "to_account_id",
                  "must differ from the source account");
    check.require(request.amount > 0, "amount", "must be more than zero");
    check.require(hasAtMostTwoDecimals(request.amount), "amount",
                  "cannot have more than two decimals");
    check.throwIfAny("the transfer is not valid");

    const Account from = accounts_.get(request.fromAccountId);
    const Account to = accounts_.get(request.toAccountId);

    const std::string fromLabel = from.number.valueOr("account " + std::to_string(request.fromAccountId));
    const std::string toLabel = to.number.valueOr("account " + std::to_string(request.toAccountId));

    if (from.status.valueOr("active") != "active") {
        refuse(fromLabel + " is " + *from.status + ": it cannot send money");
    }
    if (to.status.valueOr("active") != "active") {
        refuse(toLabel + " is " + *to.status + ": it cannot receive money");
    }
    const std::string currency = from.currency.valueOr("");
    if (from.currency && to.currency && *from.currency != *to.currency) {
        refuse("the accounts hold different currencies (" + *from.currency + " and " +
               *to.currency + "); a transfer does not convert");
    }
    if (from.available && *from.available < request.amount) {
        refuse("insufficient funds: " + money(request.amount, currency) + " requested, " +
               money(*from.available, currency) + " available on " + fromLabel);
    }

    Transfer draft;
    draft.fromAccountId = request.fromAccountId;
    draft.toAccountId = request.toAccountId;
    draft.amount = request.amount;
    if (request.description && !request.description->empty()) {
        draft.description = request.description;
    }
    return gateway().create(draft);
}

} // namespace services
} // namespace bank
