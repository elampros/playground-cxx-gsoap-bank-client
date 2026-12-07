#ifndef BANK_SERVICES_FX_RATE_SERVICE_HPP
#define BANK_SERVICES_FX_RATE_SERVICE_HPP

#include <string>

#include "bank/Clock.hpp"
#include "bank/services/Catalog.hpp"

namespace bank {
namespace services {

struct Conversion {
    double amount;
    std::string from;
    std::string to;
    double rate;              // 1 `from` = rate `to`
    double result;
    Nullable<Timestamp> asOf; // when the rate used was quoted
    bool inverted;            // only the to/from pair was quoted; rate = 1 / its rate

    Conversion() : amount(0), rate(0), result(0), inverted(false) {}
};

class FxRateService : public Catalog<FxRate> {
public:
    FxRateService(BankGateway& gateway, const Clock& clock)
        : Catalog<FxRate>(gateway.fxRates()), clock_(clock) {}

    /// Converts with the quoted from/to rate, or the inverse of the to/from
    /// one. Throws NotFoundError when neither pair is quoted.
    Conversion convert(double amount, const std::string& from, const std::string& to);

    /// Quotes a new pair: base, quote (three letter codes, different) and a
    /// positive rate are required; bid <= rate <= ask when given. The pair
    /// name is BASE/QUOTE; as_of defaults to now. ConflictError when the pair
    /// is already quoted.
    FxRate quote(const FxRate& draft);

    /// Changes rate, bid, ask or the 24h change, keeping bid <= rate <= ask
    /// against the current values; as_of becomes now. The pair cannot change.
    FxRate update(Id id, const FxRate& changes);

    FxRate remove(Id id);

private:
    Nullable<FxRate> findPair(const std::string& base, const std::string& quote);

    Clock clock_;
};

} // namespace services
} // namespace bank

#endif
