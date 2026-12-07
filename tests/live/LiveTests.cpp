// Against the real service. Skipped unless BANK_LIVE_TESTS=1, so the suite
// stays offline by default; BANK_ENDPOINT points it elsewhere.
#include "Test.hpp"

#include <cstdlib>

#include "bank/Error.hpp"
#include "bank/soap/SoapGateway.hpp"

using namespace bank;

namespace {

std::unique_ptr<BankGateway> liveGateway() {
    const char* enabled = std::getenv("BANK_LIVE_TESTS");
    if (enabled == NULL || std::string(enabled) != "1") {
        BANK_SKIP("set BANK_LIVE_TESTS=1 to run against the live service");
    }
    soap::SoapGatewayOptions options;
    const char* endpoint = std::getenv("BANK_ENDPOINT");
    if (endpoint != NULL && *endpoint != '\0') { options.endpoint = endpoint; }
    return soap::makeSoapGateway(options);
}

} // namespace

BANK_TEST(Live, listsWithPaging) {
    std::unique_ptr<BankGateway> gateway = liveGateway();
    ListQuery query;
    query.limit = 3;
    const Page<Customer> page = gateway->customers().list(query);
    BANK_CHECK_EQUAL(page.items.size(), static_cast<std::size_t>(3));
    BANK_CHECK(page.total > 3);
    BANK_CHECK(page.items[0].id.hasValue());
}

BANK_TEST(Live, writesAreKeptInTheSession) {
    std::unique_ptr<BankGateway> gateway = liveGateway();
    Customer draft;
    draft.name = std::string("Ελένη Live Test");
    draft.email = std::string("eleni.live@example.gr");
    const Customer created = gateway->customers().create(draft);
    BANK_REQUIRE(created.id.hasValue());
    BANK_CHECK(gateway->session().active);

    // The next call sees the write only because the token went back.
    const Customer fetched = gateway->customers().get(*created.id);
    BANK_CHECK_EQUAL(fetched.name.valueOr(""), std::string("Ελένη Live Test"));

    gateway->resetSession();
    BANK_CHECK_THROWS_AS(gateway->customers().get(*created.id), NotFoundError);
}

BANK_TEST(Live, faultsBecomeTypedErrors) {
    std::unique_ptr<BankGateway> gateway = liveGateway();
    BANK_CHECK_THROWS_AS(gateway->accounts().get(99999999), NotFoundError);

    Customer noEmail;
    noEmail.name = std::string("x");
    try {
        gateway->customers().create(noEmail);
        BANK_CHECK(false);
    } catch (const ValidationError& error) {
        BANK_REQUIRE_EQUAL(error.fieldErrors().size(), static_cast<std::size_t>(1));
        BANK_CHECK_EQUAL(error.fieldErrors()[0].field, std::string("email"));
    }
}

BANK_TEST(Live, unreachableIsATransportError) {
    liveGateway();  // skip with the rest
    soap::SoapGatewayOptions options;
    options.endpoint = "https://127.0.0.1:9/soap/bank";
    options.connectTimeoutSeconds = 2;
    std::unique_ptr<BankGateway> gateway = soap::makeSoapGateway(options);
    BANK_CHECK_THROWS_AS(gateway->fxRates().list(ListQuery()), TransportError);
}

BANK_TEST(Live, updatesAndDeletesWithinTheSession) {
    std::unique_ptr<BankGateway> gateway = liveGateway();
    Customer draft;
    draft.name = std::string("Νίκος Live Test");
    draft.email = std::string("nikos.live@example.gr");
    const Id id = *gateway->customers().create(draft).id;

    Customer changes;
    changes.phone = std::string("+30 210 1234567");
    const Customer updated = gateway->customers().update(id, changes);
    BANK_CHECK_EQUAL(updated.phone.valueOr(""), std::string("+30 210 1234567"));
    BANK_CHECK_EQUAL(updated.name.valueOr(""), std::string("Νίκος Live Test"));  // partial update

    gateway->customers().remove(id);
    BANK_CHECK_THROWS_AS(gateway->customers().get(id), NotFoundError);
}
