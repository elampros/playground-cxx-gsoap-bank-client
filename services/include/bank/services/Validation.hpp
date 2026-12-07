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

    void requireOneOf(const Nullable<std::string>& value, const std::vector<std::string>& allowed,
                      const std::string& field);

    bool ok() const { return errors_.empty(); }
    const std::vector<FieldError>& errors() const { return errors_; }

    /// Throws ValidationError listing every problem, if there is any.
    void throwIfAny(const std::string& summary) const;

private:
    std::vector<FieldError> errors_;
};

void requirePositiveId(Id id, const std::string& field);

} // namespace services
} // namespace bank

#endif // BANK_SERVICES_VALIDATION_HPP
