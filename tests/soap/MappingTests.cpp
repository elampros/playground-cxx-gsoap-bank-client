// The SOAP layer's own tests: they see the generated types, which nothing
// else in the project may.
#include "Test.hpp"

#include "Mapping.hpp"
#include "Namespaces.hpp"
#include "bank/Enums.hpp"
#include "bank/Error.hpp"

using namespace bank;

namespace {

/// A gSOAP context for the conversions, freed at the end of the test.
struct Context {
    Context() : ctx(soap_new1(SOAP_C_UTFSTRING)) { soap_set_namespaces(ctx, bank::soap::bankNamespaces()); }
    ~Context() {
        soap_destroy(ctx);
        soap_end(ctx);
        soap_free(ctx);
    }
    struct ::soap* ctx;
};

/// Every value of a generated enumeration, in order, must be our list.
template <class Enum>
void checkEnum(struct ::soap* ctx, const char* (*toText)(struct ::soap*, Enum),
               int (*fromText)(struct ::soap*, const char*, Enum*),
               const std::vector<std::string>& ours, const char* name) {
    for (std::size_t index = 0; index < ours.size(); ++index) {
        const std::string generated = toText(ctx, static_cast<Enum>(index));
        if (generated != ours[index]) {
            bank::test::reportFailure(__FILE__, __LINE__,
                                      std::string(name) + ": the WSDL says " + generated +
                                          " where Enums.cpp says " + ours[index]);
        }
        Enum parsed;
        BANK_CHECK(fromText(ctx, ours[index].c_str(), &parsed) == SOAP_OK);
    }
    // One past the end is not a value the WSDL knows: our list is not short.
    Enum parsed;
    BANK_CHECK(fromText(ctx, "definitely-not-a-value", &parsed) != SOAP_OK);
    ctx->error = SOAP_OK;
    const std::string beyond = toText(ctx, static_cast<Enum>(ours.size()));
    if (enums::isOneOf(beyond, ours) || beyond.find_first_not_of("0123456789") != std::string::npos) {
        bank::test::reportFailure(__FILE__, __LINE__,
                                  std::string(name) + ": the WSDL has more values than Enums.cpp (" +
                                      beyond + ")");
    }
}

} // namespace

BANK_TEST(SoapEnums, matchTheWsdl) {
    Context c;
    checkEnum(c.ctx, soap_bank__CustomerSegment2s, soap_s2bank__CustomerSegment, enums::customerSegments(), "CustomerSegment");
    checkEnum(c.ctx, soap_bank__CustomerKycStatus2s, soap_s2bank__CustomerKycStatus, enums::customerKycStatuses(), "CustomerKycStatus");
    checkEnum(c.ctx, soap_bank__AccountType2s, soap_s2bank__AccountType, enums::accountTypes(), "AccountType");
    checkEnum(c.ctx, soap_bank__AccountStatus2s, soap_s2bank__AccountStatus, enums::accountStatuses(), "AccountStatus");
    checkEnum(c.ctx, soap_bank__CardBrand2s, soap_s2bank__CardBrand, enums::cardBrands(), "CardBrand");
    checkEnum(c.ctx, soap_bank__CardType2s, soap_s2bank__CardType, enums::cardTypes(), "CardType");
    checkEnum(c.ctx, soap_bank__CardStatus2s, soap_s2bank__CardStatus, enums::cardStatuses(), "CardStatus");
    checkEnum(c.ctx, soap_bank__TransactionType2s, soap_s2bank__TransactionType, enums::transactionTypes(), "TransactionType");
    checkEnum(c.ctx, soap_bank__TransactionCategory2s, soap_s2bank__TransactionCategory, enums::transactionCategories(), "TransactionCategory");
    checkEnum(c.ctx, soap_bank__TransactionStatus2s, soap_s2bank__TransactionStatus, enums::transactionStatuses(), "TransactionStatus");
    checkEnum(c.ctx, soap_bank__TransferStatus2s, soap_s2bank__TransferStatus, enums::transferStatuses(), "TransferStatus");
}

BANK_TEST(SoapMapping, transactionRoundTrip) {
    Context c;
    bank::soap::Arena arena;
    Transaction in;
    in.accountId = Id(7);
    in.type = std::string("card");
    in.amount = -12.5;
    in.currency = std::string("EUR");
    in.description = std::string("Καφές");
    in.category = std::string("dining");
    in.cardId = Id(3);
    in.bookedAt = std::string("2026-12-07T09:30:00Z");
    in.valueDate = std::string("2026-12-08");

    const bank__Transaction* wire = bank::soap::toSoap(arena, c.ctx, in);
    BANK_REQUIRE(wire != NULL);
    BANK_CHECK(wire->id == NULL);  // never sent
    BANK_CHECK(wire->reference == NULL);
    BANK_CHECK(wire->merchant == NULL);  // absent stays absent: omitted on the wire

    const Transaction out = bank::soap::toDto(c.ctx, *wire);
    BANK_CHECK_EQUAL(out.accountId.valueOr(0), Id(7));
    BANK_CHECK_EQUAL(out.type.valueOr(""), std::string("card"));
    BANK_CHECK_EQUAL(out.amount.valueOr(0), -12.5);
    BANK_CHECK_EQUAL(out.description.valueOr(""), std::string("Καφές"));
    BANK_CHECK_EQUAL(out.category.valueOr(""), std::string("dining"));
    BANK_CHECK_EQUAL(out.bookedAt.valueOr(""), std::string("2026-12-07T09:30:00Z"));
    BANK_CHECK_EQUAL(out.valueDate.valueOr(""), std::string("2026-12-08"));
    BANK_CHECK(out.merchant.isNull());
}

BANK_TEST(SoapMapping, refusesWhatTheWireCannotCarry) {
    Context c;
    bank::soap::Arena arena;
    Account bad;
    bad.type = std::string("crypto");
    BANK_CHECK_THROWS_AS(bank::soap::toSoap(arena, c.ctx, bad), ValidationError);

    Transaction late;
    late.bookedAt = std::string("yesterday");
    BANK_CHECK_THROWS_AS(bank::soap::toSoap(arena, c.ctx, late), ValidationError);
}

BANK_TEST(SoapMapping, listQuery) {
    bank::soap::Arena arena;
    ListQuery query;
    query.page = 2;
    query.search = std::string("garcia");
    query.filters.push_back(Filter("status_in", "active,frozen"));
    _bank__ListAccounts request;
    bank::soap::fillListRequest(arena, query, request);
    BANK_REQUIRE(request.page != NULL);
    BANK_CHECK_EQUAL(*request.page, 2);
    BANK_CHECK(request.limit == NULL);
    BANK_REQUIRE(request.q != NULL);
    BANK_CHECK_EQUAL(*request.q, std::string("garcia"));
    BANK_REQUIRE_EQUAL(request.filter.size(), static_cast<std::size_t>(1));
    BANK_CHECK_EQUAL(request.filter[0]->field, std::string("status_in"));
}
