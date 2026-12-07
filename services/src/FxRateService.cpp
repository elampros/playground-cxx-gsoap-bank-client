#include "bank/services/FxRateService.hpp"

#include <algorithm>
#include <cctype>
#include <ctime>

namespace bank {
namespace services {

namespace {

std::string upper(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return text;
}

} // namespace

Nullable<FxRate> FxRateService::findPair(const std::string& base, const std::string& quote) {
    ListQuery query;
    query.limit = 1;
    query.filters.push_back(Filter("base", base));
    query.filters.push_back(Filter("quote", quote));
    const Page<FxRate> found = gateway().list(query);
    for (std::size_t index = 0; index < found.items.size(); ++index) {
        const FxRate& rate = found.items[index];
        if (rate.rate && *rate.rate > 0 && rate.base.valueOr("") == base &&
            rate.quote.valueOr("") == quote) {
            return rate;
        }
    }
    return null;
}

Conversion FxRateService::convert(double amount, const std::string& fromCode,
                                  const std::string& toCode) {
    const std::string from = upper(fromCode);
    const std::string to = upper(toCode);

    Validator check;
    check.require(amount >= 0, "amount", "cannot be negative");
    check.require(from.size() == 3, "from", "must be a three letter currency code");
    check.require(to.size() == 3, "to", "must be a three letter currency code");
    check.throwIfAny("the conversion is not valid");

    Conversion conversion;
    conversion.amount = amount;
    conversion.from = from;
    conversion.to = to;

    if (from == to) {
        conversion.rate = 1.0;
        conversion.result = amount;
        return conversion;
    }

    Nullable<FxRate> rate = findPair(from, to);
    if (rate) {
        conversion.rate = *rate->rate;
    } else {
        rate = findPair(to, from);
        if (!rate) {
            throw NotFoundError("not_found", "no rate is quoted between " + from + " and " + to);
        }
        conversion.rate = 1.0 / *rate->rate;
        conversion.inverted = true;
    }
    conversion.asOf = rate->asOf;
    conversion.result = amount * conversion.rate;
    return conversion;
}

namespace {

void checkSpread(Validator& check, const Nullable<double>& rate, const Nullable<double>& bid,
                 const Nullable<double>& ask) {
    if (rate) { check.require(*rate > 0, "rate", "must be more than zero"); }
    if (bid) { check.require(*bid > 0, "bid", "must be more than zero"); }
    if (ask) { check.require(*ask > 0, "ask", "must be more than zero"); }
    if (bid && ask) { check.require(*bid <= *ask, "bid", "cannot be above the ask"); }
    if (bid && rate) { check.require(*bid <= *rate, "bid", "cannot be above the rate"); }
    if (ask && rate) { check.require(*rate <= *ask, "ask", "cannot be below the rate"); }
}

} // namespace

FxRate FxRateService::quote(const FxRate& draft) {
    FxRate clean;
    if (draft.base) { clean.base = upper(*draft.base); }
    if (draft.quote) { clean.quote = upper(*draft.quote); }

    Validator check;
    check.requirePresent(clean.base, "base");
    check.requirePresent(clean.quote, "quote");
    check.requirePresent(draft.rate, "rate");
    check.requireCurrency(clean.base, "base");
    check.requireCurrency(clean.quote, "quote");
    if (clean.base && clean.quote) {
        check.require(*clean.base != *clean.quote, "quote", "must differ from the base");
    }
    checkSpread(check, draft.rate, draft.bid, draft.ask);
    check.requireTimestamp(draft.asOf, "as_of");
    check.throwIfAny("the rate cannot be quoted");

    if (findPair(*clean.base, *clean.quote)) {
        throw ConflictError("conflict", *clean.base + "/" + *clean.quote +
                                            " is already quoted: update that rate instead");
    }

    clean.pair = *clean.base + "/" + *clean.quote;
    clean.rate = draft.rate;
    clean.bid = draft.bid;
    clean.ask = draft.ask;
    clean.change24hPct = draft.change24hPct;
    std::time_t asOf = clock_();
    if (draft.asOf) { parseTimestamp(*draft.asOf, asOf); }
    clean.asOf = toTimestamp(asOf);
    return gateway().create(clean);
}

FxRate FxRateService::update(Id id, const FxRate& changes) {
    requirePositiveId(id, "id");
    requireSomeChange(anyPresent(changes.rate, changes.bid, changes.ask, changes.change24hPct,
                                 changes.pair, changes.base, changes.quote, changes.asOf));
    Validator check;
    const std::string newPair = "cannot be changed: quote a new pair";
    check.forbid(changes.pair, "pair", newPair);
    check.forbid(changes.base, "base", newPair);
    check.forbid(changes.quote, "quote", newPair);
    check.forbid(changes.asOf, "as_of", "is the time of the update");
    check.throwIfAny("the rate cannot be changed");

    const FxRate current = gateway().get(id);
    checkSpread(check, changes.rate ? changes.rate : current.rate,
                changes.bid ? changes.bid : current.bid, changes.ask ? changes.ask : current.ask);
    check.throwIfAny("the rate cannot be changed");

    FxRate clean;
    clean.rate = changes.rate;
    clean.bid = changes.bid;
    clean.ask = changes.ask;
    clean.change24hPct = changes.change24hPct;
    clean.asOf = toTimestamp(clock_());
    return gateway().update(id, clean);
}

FxRate FxRateService::remove(Id id) {
    requirePositiveId(id, "id");
    gateway().get(id);
    return gateway().remove(id);
}

} // namespace services
} // namespace bank
