#include "bank/services/FxRateService.hpp"

#include <algorithm>
#include <cctype>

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

} // namespace services
} // namespace bank
