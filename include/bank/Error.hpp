// bank/Error.hpp - everything that can go wrong, as exceptions.
//
// The hierarchy mirrors how callers branch, in the spirit of mysqlw's:
//
//   Error                          (std::runtime_error)
//   ├── TransportError             could not talk to the service (DNS, TCP, TLS, HTTP)
//   │   └── TimeoutError           a connect/send/receive timeout expired
//   ├── ProtocolError              the service answered something we cannot read
//   ├── ServiceError               the service refused the request (a ServiceFault)
//   │   ├── ValidationError        invalid_params: carries the per-field errors
//   │   ├── NotFoundError          not_found
//   │   ├── ConflictError          conflict
//   │   ├── PreconditionError      precondition (e.g. insufficient funds)
//   │   ├── UnauthorizedError      unauthorized
//   │   ├── RateLimitedError       rate_limited            (retryable)
//   │   └── ServerError            server, or a code we do not know (retryable)
//   ├── UsageError                 the library was used wrongly: a caller bug
//   └── NullValueError             an absent Nullable was read as a value
//
// Nothing here knows how the service is reached. The SOAP gateway translates
// its faults into these; a fake gateway in tests throws them directly.
#ifndef BANK_ERROR_HPP
#define BANK_ERROR_HPP

#include <stdexcept>
#include <string>
#include <vector>

namespace bank {

enum class ErrorCategory {
    Transport,
    Timeout,
    Protocol,
    InvalidParams,
    NotFound,
    Conflict,
    Precondition,
    Unauthorized,
    RateLimited,
    Server,
    Usage,
    NullValue
};

/// A short, stable name for the category ("not_found", "transport", ...).
const char* categoryName(ErrorCategory category);

class Error : public std::runtime_error {
public:
    Error(ErrorCategory category, const std::string& message)
        : std::runtime_error(message), category_(category) {}

    ErrorCategory category() const { return category_; }

    /// True when the same request may succeed if simply sent again.
    bool isRetryable() const {
        return category_ == ErrorCategory::Transport || category_ == ErrorCategory::Timeout ||
               category_ == ErrorCategory::RateLimited || category_ == ErrorCategory::Server;
    }

private:
    ErrorCategory category_;
};

class TransportError : public Error {
public:
    explicit TransportError(const std::string& message)
        : Error(ErrorCategory::Transport, message) {}

protected:
    TransportError(ErrorCategory category, const std::string& message) : Error(category, message) {}
};

class TimeoutError : public TransportError {
public:
    explicit TimeoutError(const std::string& message)
        : TransportError(ErrorCategory::Timeout, message) {}
};

class ProtocolError : public Error {
public:
    explicit ProtocolError(const std::string& message) : Error(ErrorCategory::Protocol, message) {}
};

/// One field the service (or our own validation) refused, and why.
struct FieldError {
    std::string field;
    std::string message;

    FieldError() {}
    FieldError(const std::string& fieldName, const std::string& text)
        : field(fieldName), message(text) {}
};

class ServiceError : public Error {
public:
    /// `code` is the service's own code ("not_found", "invalid_params", ...).
    ServiceError(ErrorCategory category, const std::string& code, const std::string& message,
                 const std::vector<FieldError>& fieldErrors = std::vector<FieldError>())
        : Error(category, message), code_(code), fieldErrors_(fieldErrors) {}

    const std::string& code() const { return code_; }
    const std::vector<FieldError>& fieldErrors() const { return fieldErrors_; }

private:
    std::string code_;
    std::vector<FieldError> fieldErrors_;
};

#define BANK_DECLARE_SERVICE_ERROR(Name, Category)                                         \
    class Name : public ServiceError {                                                     \
    public:                                                                                \
        Name(const std::string& code, const std::string& message,                          \
             const std::vector<FieldError>& fieldErrors = std::vector<FieldError>())       \
            : ServiceError(ErrorCategory::Category, code, message, fieldErrors) {}         \
    };

BANK_DECLARE_SERVICE_ERROR(ValidationError, InvalidParams)
BANK_DECLARE_SERVICE_ERROR(NotFoundError, NotFound)
BANK_DECLARE_SERVICE_ERROR(ConflictError, Conflict)
BANK_DECLARE_SERVICE_ERROR(PreconditionError, Precondition)
BANK_DECLARE_SERVICE_ERROR(UnauthorizedError, Unauthorized)
BANK_DECLARE_SERVICE_ERROR(RateLimitedError, RateLimited)
BANK_DECLARE_SERVICE_ERROR(ServerError, Server)

#undef BANK_DECLARE_SERVICE_ERROR

/// Throws the ServiceError subclass that matches the service's code.
/// An unknown code becomes a ServerError, so nothing is silently dropped.
[[noreturn]] void throwServiceError(const std::string& code, const std::string& message,
                                    const std::vector<FieldError>& fieldErrors);

class UsageError : public Error {
public:
    explicit UsageError(const std::string& message) : Error(ErrorCategory::Usage, message) {}
};

class NullValueError : public Error {
public:
    explicit NullValueError(const std::string& message)
        : Error(ErrorCategory::NullValue, message) {}
};

} // namespace bank

#endif // BANK_ERROR_HPP
