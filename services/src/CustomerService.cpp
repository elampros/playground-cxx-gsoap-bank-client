#include "bank/services/CustomerService.hpp"

#include <cctype>
#include <sstream>

#include "bank/Enums.hpp"

namespace bank {
namespace services {

namespace {

bool looksLikeEmail(const std::string& text) {
    const std::string::size_type at = text.find('@');
    return at != std::string::npos && at > 0 && text.find('.', at) != std::string::npos &&
           text.find(' ') == std::string::npos && text[text.size() - 1] != '.';
}

bool looksLikeIsoDate(const std::string& text) {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') { return false; }
    for (std::size_t index = 0; index < text.size(); ++index) {
        if (index == 4 || index == 7) { continue; }
        if (!std::isdigit(static_cast<unsigned char>(text[index]))) { return false; }
    }
    const int month = std::atoi(text.substr(5, 2).c_str());
    const int day = std::atoi(text.substr(8, 2).c_str());
    return month >= 1 && month <= 12 && day >= 1 && day <= 31;
}

} // namespace

Customer CustomerService::create(const Customer& draft) {
    Validator check;
    check.requirePresent(draft.name, "name");
    check.requirePresent(draft.email, "email");
    if (draft.email && !draft.email->empty()) {
        check.require(looksLikeEmail(*draft.email), "email", "is not an email address");
    }
    if (draft.dateOfBirth) {
        check.require(looksLikeIsoDate(*draft.dateOfBirth), "date_of_birth",
                      "must be a date as YYYY-MM-DD");
    }
    check.requireOneOf(draft.segment, enums::customerSegments(), "segment");
    check.requireOneOf(draft.kycStatus, enums::customerKycStatuses(), "kyc_status");
    if (draft.riskScore) {
        check.require(*draft.riskScore >= 0 && *draft.riskScore <= 100, "risk_score",
                      "must be between 0 and 100");
    }
    check.throwIfAny("the customer cannot be created");

    Customer clean = draft;
    clean.id = null;
    clean.createdAt = null;
    clean.updatedAt = null;
    return gateway().create(clean);
}

Page<Account> CustomerService::accountsOf(Id customerId, const ListQuery& query) {
    requirePositiveId(customerId, "customer_id");
    std::ostringstream id;
    id << customerId;
    ListQuery scoped = query;
    scoped.filters.push_back(Filter("customer_id", id.str()));
    return accounts_.list(scoped);
}

} // namespace services
} // namespace bank
