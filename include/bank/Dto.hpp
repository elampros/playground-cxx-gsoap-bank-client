// bank/Dto.hpp - the bank's records, as plain C++ values.
//
// These are our own types, not the generated SOAP ones: services and the CLI
// use only these. Almost every field is optional on the wire (minOccurs=0,
// nillable), so almost every field is a Nullable; reading an absent one throws
// NullValueError instead of returning a silent zero.
//
// Representation choices:
//   - ids are Id (int64)
//   - date-times are Timestamp: ISO 8601 text in UTC, e.g. 2026-12-07T17:48:41Z
//   - dates are Date: ISO 8601 text, e.g. 2026-12-07
//   - enumerations are their wire text ("retail", "checking", ...); the allowed
//     values are listed in bank/Enums.hpp
//   - money is double, because that is what the service exchanges (xs:double)
//   - address and counterparty are JSON text, as the service defines them
#ifndef BANK_DTO_HPP
#define BANK_DTO_HPP

#include <cstdint>
#include <string>
#include <vector>

#include "bank/Nullable.hpp"

namespace bank {

typedef std::int64_t Id;
typedef std::string Timestamp;
typedef std::string Date;

struct Customer {
    Nullable<Id> id;
    Nullable<Timestamp> createdAt;
    Nullable<Timestamp> updatedAt;
    Nullable<std::string> name;           // required on create
    Nullable<std::string> email;          // required on create
    Nullable<std::string> phone;
    Nullable<Date> dateOfBirth;
    Nullable<std::string> address;        // JSON text
    Nullable<std::string> segment;        // Enums: customerSegments()
    Nullable<std::string> kycStatus;      // Enums: customerKycStatuses()
    Nullable<std::int64_t> riskScore;
};

struct Account {
    Nullable<Id> id;
    Nullable<Timestamp> createdAt;
    Nullable<Timestamp> updatedAt;
    Nullable<std::string> number;
    Nullable<std::string> iban;
    Nullable<Id> customerId;              // required on create
    Nullable<std::string> type;           // required on create; Enums: accountTypes()
    Nullable<std::string> nickname;
    Nullable<std::string> currency;
    Nullable<double> balance;
    Nullable<double> available;
    Nullable<double> creditLimit;
    Nullable<double> interestRate;
    Nullable<std::string> status;         // Enums: accountStatuses()
    Nullable<Date> openedAt;
};

struct Card {
    Nullable<Id> id;
    Nullable<Timestamp> createdAt;
    Nullable<Timestamp> updatedAt;
    Nullable<Id> accountId;               // required on create
    Nullable<Id> customerId;              // required on create
    Nullable<std::string> brand;          // Enums: cardBrands()
    Nullable<std::string> type;           // Enums: cardTypes()
    Nullable<std::string> maskedNumber;
    Nullable<std::string> last4;
    Nullable<std::string> holderName;
    Nullable<std::string> expires;
    Nullable<std::string> status;         // Enums: cardStatuses()
    Nullable<bool> contactless;
    Nullable<double> dailyLimit;
};

struct Transaction {
    Nullable<Id> id;
    Nullable<Timestamp> createdAt;
    Nullable<Timestamp> updatedAt;
    Nullable<Id> accountId;               // required on create
    Nullable<std::string> reference;
    Nullable<std::string> type;           // Enums: transactionTypes()
    Nullable<double> amount;              // required on create; negative leaves the account
    Nullable<std::string> currency;
    Nullable<double> balanceAfter;
    Nullable<std::string> description;
    Nullable<std::string> merchant;
    Nullable<std::string> category;       // Enums: transactionCategories()
    Nullable<std::string> status;         // Enums: transactionStatuses()
    Nullable<Id> cardId;
    Nullable<std::string> counterparty;   // JSON text
    Nullable<Timestamp> bookedAt;         // required on create
    Nullable<Date> valueDate;
};

struct Transfer {
    Nullable<Id> id;
    Nullable<Timestamp> createdAt;
    Nullable<Timestamp> updatedAt;
    Nullable<Id> fromAccountId;           // required on create
    Nullable<Id> toAccountId;             // required on create
    Nullable<double> amount;              // required on create
    Nullable<std::string> currency;
    Nullable<std::string> description;
    Nullable<std::string> status;         // Enums: transferStatuses()
    Nullable<Id> debitTransactionId;
    Nullable<Id> creditTransactionId;
    Nullable<Date> scheduledFor;
    Nullable<Timestamp> executedAt;
};

struct FxRate {
    Nullable<Id> id;
    Nullable<Timestamp> createdAt;
    Nullable<Timestamp> updatedAt;
    Nullable<std::string> pair;
    Nullable<std::string> base;
    Nullable<std::string> quote;
    Nullable<double> rate;
    Nullable<double> bid;
    Nullable<double> ask;
    Nullable<double> change24hPct;
    Nullable<Timestamp> asOf;
};

/// A field filter, as the service defines it: `field` is a field name with an
/// optional operator suffix (amount_lt, name_like, status_in, ...).
struct Filter {
    std::string field;
    Nullable<std::string> value;

    Filter() {}
    Filter(const std::string& fieldName, const std::string& text) : field(fieldName), value(text) {}
};

/// What to list: everything is optional; the service has defaults.
struct ListQuery {
    Nullable<int> page;                   // 1-based
    Nullable<int> limit;
    Nullable<std::string> sort;           // field name, "-field" for descending
    Nullable<std::string> search;         // free text ("q")
    std::vector<Filter> filters;
};

/// One page of a list.
template <class T>
struct Page {
    std::vector<T> items;
    int page;
    int limit;
    int total;
    int pages;

    Page() : page(0), limit(0), total(0), pages(0) {}
};

} // namespace bank

#endif // BANK_DTO_HPP
