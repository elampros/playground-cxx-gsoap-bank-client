// bank/Enums.hpp - the values each enumerated field accepts.
//
// Domain knowledge, kept apart from the SOAP layer so the CLI can offer the
// choices and services can check them before anything is sent. A test checks
// these lists against the generated SOAP enumerations, so they cannot drift
// from the WSDL unnoticed.
#ifndef BANK_ENUMS_HPP
#define BANK_ENUMS_HPP

#include <string>
#include <vector>

namespace bank {
namespace enums {

const std::vector<std::string>& customerSegments();
const std::vector<std::string>& customerKycStatuses();
const std::vector<std::string>& accountTypes();
const std::vector<std::string>& accountStatuses();
const std::vector<std::string>& cardBrands();
const std::vector<std::string>& cardTypes();
const std::vector<std::string>& cardStatuses();
const std::vector<std::string>& transactionTypes();
const std::vector<std::string>& transactionCategories();
const std::vector<std::string>& transactionStatuses();
const std::vector<std::string>& transferStatuses();

/// True when `value` is one of `allowed`.
bool isOneOf(const std::string& value, const std::vector<std::string>& allowed);

/// "a, b, c" - for messages.
std::string join(const std::vector<std::string>& values);

} // namespace enums
} // namespace bank

#endif // BANK_ENUMS_HPP
