#include "bank/Error.hpp"

namespace bank {

const char* categoryName(ErrorCategory category) {
    switch (category) {
    case ErrorCategory::Transport:     return "transport";
    case ErrorCategory::Timeout:       return "timeout";
    case ErrorCategory::Protocol:      return "protocol";
    case ErrorCategory::InvalidParams: return "invalid_params";
    case ErrorCategory::NotFound:      return "not_found";
    case ErrorCategory::Conflict:      return "conflict";
    case ErrorCategory::Precondition:  return "precondition";
    case ErrorCategory::Unauthorized:  return "unauthorized";
    case ErrorCategory::RateLimited:   return "rate_limited";
    case ErrorCategory::Server:        return "server";
    case ErrorCategory::Usage:         return "usage";
    case ErrorCategory::NullValue:     return "null_value";
    }
    return "unknown";
}

void throwServiceError(const std::string& code, const std::string& message,
                       const std::vector<FieldError>& fieldErrors) {
    if (code == "invalid_params") { throw ValidationError(code, message, fieldErrors); }
    if (code == "not_found")      { throw NotFoundError(code, message, fieldErrors); }
    if (code == "conflict")       { throw ConflictError(code, message, fieldErrors); }
    if (code == "precondition")   { throw PreconditionError(code, message, fieldErrors); }
    if (code == "unauthorized")   { throw UnauthorizedError(code, message, fieldErrors); }
    if (code == "rate_limited")   { throw RateLimitedError(code, message, fieldErrors); }
    throw ServerError(code, message, fieldErrors);
}

} // namespace bank
