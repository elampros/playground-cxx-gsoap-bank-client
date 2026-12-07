#include "bank/services/CustomerService.hpp"

#include "bank/Enums.hpp"

namespace bank {
namespace services {

namespace {

/// The checks every present field must pass, on create and on update.
void checkFields(Validator& check, const Customer& customer) {
    check.notBlank(customer.name, "name");
    check.notBlank(customer.email, "email");
    check.requireEmail(customer.email, "email");
    check.requireIsoDate(customer.dateOfBirth, "date_of_birth");
    check.requireOneOf(customer.segment, enums::customerSegments(), "segment");
    check.requireOneOf(customer.kycStatus, enums::customerKycStatuses(), "kyc_status");
    if (customer.riskScore) {
        check.require(*customer.riskScore >= 0 && *customer.riskScore <= 100, "risk_score",
                      "must be between 0 and 100");
    }
}

/// What the server sets is never sent.
Customer withoutServerFields(const Customer& customer) {
    Customer clean = customer;
    clean.id = null;
    clean.createdAt = null;
    clean.updatedAt = null;
    return clean;
}

} // namespace

Customer CustomerService::create(const Customer& draft) {
    Validator check;
    check.requirePresent(draft.name, "name");
    check.requirePresent(draft.email, "email");
    checkFields(check, draft);
    check.throwIfAny("the customer cannot be created");
    return gateway().create(withoutServerFields(draft));
}

Customer CustomerService::update(Id id, const Customer& changes) {
    requirePositiveId(id, "id");
    const Customer clean = withoutServerFields(changes);
    requireSomeChange(anyPresent(clean.name, clean.email, clean.phone, clean.dateOfBirth,
                                 clean.address, clean.segment, clean.kycStatus, clean.riskScore));
    Validator check;
    checkFields(check, clean);
    check.throwIfAny("the customer cannot be changed");
    return gateway().update(id, clean);
}

Customer CustomerService::remove(Id id) {
    requirePositiveId(id, "id");
    const Customer customer = gateway().get(id);
    ListQuery query;
    query.limit = 1;
    const Page<Account> accounts = accountsOf(id, query);
    if (accounts.total > 0) {
        throw ConflictError("conflict",
                            customer.name.valueOr("customer " + idText(id)) + " still holds " +
                                idText(accounts.total) +
                                (accounts.total == 1 ? " account" : " accounts") +
                                ": close and delete them first");
    }
    return gateway().remove(id);
}

Page<Account> CustomerService::accountsOf(Id customerId, const ListQuery& query) {
    requirePositiveId(customerId, "customer_id");
    ListQuery scoped = query;
    scoped.filters.push_back(Filter("customer_id", idText(customerId)));
    return accounts_.list(scoped);
}

} // namespace services
} // namespace bank
