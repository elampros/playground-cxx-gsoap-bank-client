#include "bank/Enums.hpp"

#include <algorithm>

namespace bank {
namespace enums {

namespace {

std::vector<std::string> make(std::initializer_list<const char*> values) {
    return std::vector<std::string>(values.begin(), values.end());
}

} // namespace

#define BANK_ENUM_LIST(function, ...)                                     \
    const std::vector<std::string>& function() {                          \
        static const std::vector<std::string> values = make({__VA_ARGS__}); \
        return values;                                                    \
    }

BANK_ENUM_LIST(customerSegments, "retail", "premium", "business", "student")
BANK_ENUM_LIST(customerKycStatuses, "pending", "verified", "rejected")
BANK_ENUM_LIST(accountTypes, "checking", "savings", "credit", "loan")
BANK_ENUM_LIST(accountStatuses, "active", "frozen", "closed")
BANK_ENUM_LIST(cardBrands, "visa", "mastercard", "amex")
BANK_ENUM_LIST(cardTypes, "debit", "credit", "virtual")
BANK_ENUM_LIST(cardStatuses, "active", "blocked", "expired", "lost")
BANK_ENUM_LIST(transactionTypes, "card", "transfer", "deposit", "withdrawal", "fee", "interest",
               "payment", "refund")
BANK_ENUM_LIST(transactionCategories, "groceries", "dining", "transport", "fuel", "shopping",
               "utilities", "entertainment", "health", "travel", "subscriptions", "transfer",
               "income", "fees", "other")
BANK_ENUM_LIST(transactionStatuses, "pending", "posted", "reversed")
BANK_ENUM_LIST(transferStatuses, "completed", "pending", "failed", "reversed")

#undef BANK_ENUM_LIST

bool isOneOf(const std::string& value, const std::vector<std::string>& allowed) {
    return std::find(allowed.begin(), allowed.end(), value) != allowed.end();
}

std::string join(const std::vector<std::string>& values) {
    std::string out;
    for (std::size_t index = 0; index < values.size(); ++index) {
        if (index > 0) { out += ", "; }
        out += values[index];
    }
    return out;
}

} // namespace enums
} // namespace bank
