#include "bank/services/Validation.hpp"

#include <cctype>
#include <cmath>
#include <ctime>
#include <sstream>

#include "bank/Clock.hpp"
#include "bank/Enums.hpp"

namespace bank {
namespace services {

namespace {

bool looksLikeEmail(const std::string& text) {
    const std::string::size_type at = text.find('@');
    return at != std::string::npos && at > 0 && text.find('.', at) != std::string::npos &&
           text.find(' ') == std::string::npos && text[text.size() - 1] != '.';
}

} // namespace

bool isCurrencyCode(const std::string& text) {
    if (text.size() != 3) { return false; }
    for (std::size_t index = 0; index < text.size(); ++index) {
        if (!std::isupper(static_cast<unsigned char>(text[index]))) { return false; }
    }
    return true;
}

bool hasAtMostTwoDecimals(double amount) {
    const double cents = amount * 100.0;
    return std::fabs(cents - std::floor(cents + 0.5)) < 1e-6;
}

std::string idText(Id id) {
    std::ostringstream out;
    out << id;
    return out.str();
}

void Validator::requireOneOf(const Nullable<std::string>& value,
                             const std::vector<std::string>& allowed, const std::string& field) {
    if (value) {
        require(enums::isOneOf(*value, allowed), field, "must be one of: " + enums::join(allowed));
    }
}

void Validator::requireEmail(const Nullable<std::string>& value, const std::string& field) {
    if (value && !value->empty()) {
        require(looksLikeEmail(*value), field, "is not an email address");
    }
}

void Validator::requireIsoDate(const Nullable<std::string>& value, const std::string& field) {
    if (value) { require(isIsoDate(*value), field, "must be a date as YYYY-MM-DD"); }
}

void Validator::requireTimestamp(const Nullable<std::string>& value, const std::string& field) {
    std::time_t ignored = 0;
    if (value) {
        require(parseTimestamp(*value, ignored), field,
                "must be a date and time as YYYY-MM-DD HH:MM (UTC)");
    }
}

void Validator::requireCurrency(const Nullable<std::string>& value, const std::string& field) {
    if (value) {
        require(isCurrencyCode(*value), field, "must be a three letter ISO code such as EUR");
    }
}

void Validator::requireMoney(const Nullable<double>& value, const std::string& field) {
    if (value) { require(hasAtMostTwoDecimals(*value), field, "cannot have more than two decimals"); }
}

void Validator::requireAtLeast(const Nullable<double>& value, double lowest,
                               const std::string& field) {
    if (value) {
        std::ostringstream problem;
        problem << "cannot be less than " << lowest;
        require(*value >= lowest, field, problem.str());
    }
}

void Validator::throwIfAny(const std::string& summary) const {
    if (errors_.empty()) { return; }
    std::string message = summary + ":";
    for (std::size_t index = 0; index < errors_.size(); ++index) {
        message += (index == 0 ? " " : "; ") + errors_[index].field + " " + errors_[index].message;
    }
    throw ValidationError("invalid_params", message, errors_);
}

void requirePositiveId(Id id, const std::string& field) {
    Validator check;
    check.require(id > 0, field, "must be a positive id");
    check.throwIfAny("invalid " + field);
}

void requireSomeChange(bool changed) {
    if (!changed) { throw ValidationError("invalid_params", "nothing to change"); }
}

} // namespace services
} // namespace bank
