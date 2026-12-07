#include "Test.hpp"

#include "bank/Enums.hpp"
#include "bank/Error.hpp"
#include "bank/Nullable.hpp"

using namespace bank;

BANK_TEST(Nullable, emptyThrowsOnRead) {
    Nullable<int> empty;
    BANK_CHECK(empty.isNull());
    BANK_CHECK_THROWS_AS(empty.value(), NullValueError);
    BANK_CHECK_EQUAL(empty.valueOr(7), 7);
}

BANK_TEST(Nullable, holdsAndResets) {
    Nullable<std::string> name = std::string("Ελένη");
    BANK_CHECK(name.hasValue());
    BANK_CHECK_EQUAL(*name, std::string("Ελένη"));
    name = null;
    BANK_CHECK(name.isNull());
}

BANK_TEST(Errors, serviceCodesMapToTypes) {
    std::vector<FieldError> fields;
    fields.push_back(FieldError("email", "is required"));
    BANK_CHECK_THROWS_AS(throwServiceError("invalid_params", "m", fields), ValidationError);
    BANK_CHECK_THROWS_AS(throwServiceError("not_found", "m", fields), NotFoundError);
    BANK_CHECK_THROWS_AS(throwServiceError("conflict", "m", fields), ConflictError);
    BANK_CHECK_THROWS_AS(throwServiceError("precondition", "m", fields), PreconditionError);
    BANK_CHECK_THROWS_AS(throwServiceError("unauthorized", "m", fields), UnauthorizedError);
    BANK_CHECK_THROWS_AS(throwServiceError("rate_limited", "m", fields), RateLimitedError);
    BANK_CHECK_THROWS_AS(throwServiceError("something new", "m", fields), ServerError);
}

BANK_TEST(Errors, validationKeepsFieldErrors) {
    std::vector<FieldError> fields;
    fields.push_back(FieldError("email", "is required"));
    try {
        throwServiceError("invalid_params", "email is required.", fields);
    } catch (const ValidationError& error) {
        BANK_CHECK_EQUAL(error.code(), std::string("invalid_params"));
        BANK_REQUIRE_EQUAL(error.fieldErrors().size(), static_cast<std::size_t>(1));
        BANK_CHECK_EQUAL(error.fieldErrors()[0].field, std::string("email"));
        BANK_CHECK(!error.isRetryable());
    }
}

BANK_TEST(Errors, retryableCategories) {
    BANK_CHECK(TransportError("x").isRetryable());
    BANK_CHECK(TimeoutError("x").isRetryable());
    BANK_CHECK(RateLimitedError("rate_limited", "x").isRetryable());
    BANK_CHECK(ServerError("server", "x").isRetryable());
    BANK_CHECK(!NotFoundError("not_found", "x").isRetryable());
    BANK_CHECK(!ProtocolError("x").isRetryable());
}

BANK_TEST(Enums, membership) {
    BANK_CHECK(enums::isOneOf("savings", enums::accountTypes()));
    BANK_CHECK(!enums::isOneOf("Savings", enums::accountTypes()));
    BANK_CHECK_EQUAL(enums::join(enums::cardBrands()), std::string("visa, mastercard, amex"));
}
