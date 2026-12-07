#include "bank/services/Validation.hpp"

#include "bank/Enums.hpp"

namespace bank {
namespace services {

void Validator::requireOneOf(const Nullable<std::string>& value,
                             const std::vector<std::string>& allowed, const std::string& field) {
    if (value) {
        require(enums::isOneOf(*value, allowed), field, "must be one of: " + enums::join(allowed));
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

} // namespace services
} // namespace bank
