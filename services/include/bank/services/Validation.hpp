// bank/services/Validation.hpp - collecting what is wrong with an input.
//
// Problems are gathered, not thrown one by one, so the user sees every
// mistake at once. They are reported as the same ValidationError the service
// itself would send, so callers handle both alike.
#ifndef BANK_SERVICES_VALIDATION_HPP
#define BANK_SERVICES_VALIDATION_HPP

#include <string>
#include <vector>

#include "bank/Dto.hpp"
#include "bank/Error.hpp"

namespace bank {
namespace services {

class Validator {
public:
    void require(bool condition, const std::string& field, const std::string& problem) {
        if (!condition) { errors_.push_back(FieldError(field, problem)); }
    }

    void requirePresent(const Nullable<std::string>& value, const std::string& field) {
        require(value.hasValue() && !value->empty(), field, "is required");
    }

    template <class T>
    void requirePresent(const Nullable<T>& value, const std::string& field) {
        require(value.hasValue(), field, "is required");
    }

    /// A field the operation does not change: refused when present.
    template <class T>
    void forbid(const Nullable<T>& value, const std::string& field,
                const std::string& reason = "cannot be changed") {
        require(!value.hasValue(), field, reason);
    }

    /// Present means "change it", and it cannot be changed to nothing.
    void notBlank(const Nullable<std::string>& value, const std::string& field) {
        if (value) { require(!value->empty(), field, "cannot be empty"); }
    }

    void requireOneOf(const Nullable<std::string>& value, const std::vector<std::string>& allowed,
                      const std::string& field);
    void requireEmail(const Nullable<std::string>& value, const std::string& field);
    void requireIsoDate(const Nullable<std::string>& value, const std::string& field);
    void requireTimestamp(const Nullable<std::string>& value, const std::string& field);
    void requireCurrency(const Nullable<std::string>& value, const std::string& field);
    void requireMoney(const Nullable<double>& value, const std::string& field);   // <= 2 decimals
    void requireAtLeast(const Nullable<double>& value, double lowest, const std::string& field);

    bool ok() const { return errors_.empty(); }
    const std::vector<FieldError>& errors() const { return errors_; }

    /// Throws ValidationError listing every problem, if there is any.
    void throwIfAny(const std::string& summary) const;

private:
    std::vector<FieldError> errors_;
};

void requirePositiveId(Id id, const std::string& field);

/// Throws ValidationError("nothing to change") when `changed` is false.
void requireSomeChange(bool changed);

inline bool anyPresent() { return false; }

/// True when at least one of the fields is present.
template <class T, class... Rest>
bool anyPresent(const Nullable<T>& first, const Rest&... rest) {
    return first.hasValue() || anyPresent(rest...);
}

bool isCurrencyCode(const std::string& text);
bool hasAtMostTwoDecimals(double amount);
std::string idText(Id id);

} // namespace services
} // namespace bank

#endif // BANK_SERVICES_VALIDATION_HPP
