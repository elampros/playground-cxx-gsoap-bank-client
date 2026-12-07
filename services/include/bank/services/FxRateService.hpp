#ifndef BANK_SERVICES_FX_RATE_SERVICE_HPP
#define BANK_SERVICES_FX_RATE_SERVICE_HPP

#include <string>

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
    explicit FxRateService(BankGateway& gateway) : Catalog<FxRate>(gateway.fxRates()) {}

    /// Converts with the quoted from/to rate, or the inverse of the to/from
    /// one. Throws NotFoundError when neither pair is quoted.
    Conversion convert(double amount, const std::string& from, const std::string& to);

private:
    Nullable<FxRate> findPair(const std::string& base, const std::string& quote);
};

} // namespace services
} // namespace bank

#endif
