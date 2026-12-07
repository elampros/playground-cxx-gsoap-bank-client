#include "Mapping.hpp"

#include <string>

#include "bank/Error.hpp"

namespace bank {
namespace soap {

namespace {

// ---------------------------------------------------------------------------
//  gSOAP -> DTO
// ---------------------------------------------------------------------------

template <class T>
Nullable<T> in(const T* value) {
    return value != NULL ? Nullable<T>(*value) : Nullable<T>();
}

Nullable<Id> inId(const LONG64* value) {
    return value != NULL ? Nullable<Id>(static_cast<Id>(*value)) : Nullable<Id>();
}

Nullable<Timestamp> inTime(struct ::soap* ctx, const time_t* value) {
    if (value == NULL) { return Nullable<Timestamp>(); }
    return Nullable<Timestamp>(std::string(soap_dateTime2s(ctx, *value)));
}

template <class Enum>
Nullable<std::string> inEnum(struct ::soap* ctx, const Enum* value,
                             const char* (*toText)(struct ::soap*, Enum)) {
    if (value == NULL) { return Nullable<std::string>(); }
    const char* text = toText(ctx, *value);
    return Nullable<std::string>(std::string(text != NULL ? text : ""));
}

// ---------------------------------------------------------------------------
//  DTO -> gSOAP
// ---------------------------------------------------------------------------

[[noreturn]] void refuse(const char* field, const std::string& problem) {
    std::vector<FieldError> errors;
    errors.push_back(FieldError(field, problem));
    throw ValidationError("invalid_params", std::string(field) + " " + problem, errors);
}

template <class T>
T* out(Arena& arena, const Nullable<T>& value) {
    return value ? arena.make<T>(*value) : NULL;
}

LONG64* outId(Arena& arena, const Nullable<Id>& value) {
    return value ? arena.make<LONG64>(static_cast<LONG64>(*value)) : NULL;
}

time_t* outTime(Arena& arena, struct ::soap* ctx, const Nullable<Timestamp>& value,
                const char* field) {
    if (!value) { return NULL; }
    time_t parsed = 0;
    if (soap_s2dateTime(ctx, value->c_str(), &parsed) != SOAP_OK) {
        ctx->error = SOAP_OK;
        refuse(field, "is not an ISO 8601 date-time (e.g. 2026-12-07T09:30:00Z): " + *value);
    }
    return arena.make<time_t>(parsed);
}

template <class Enum>
Enum* outEnum(Arena& arena, struct ::soap* ctx, const Nullable<std::string>& value,
              int (*fromText)(struct ::soap*, const char*, Enum*), const char* field) {
    if (!value) { return NULL; }
    Enum parsed;
    if (fromText(ctx, value->c_str(), &parsed) != SOAP_OK) {
        ctx->error = SOAP_OK;
        refuse(field, "has a value the service does not know: " + *value);
    }
    return arena.make<Enum>(parsed);
}

} // namespace

// ---------------------------------------------------------------------------
//  Customer
// ---------------------------------------------------------------------------

Customer toDto(struct ::soap* ctx, const bank__Customer& in_) {
    Customer out_;
    out_.id = inId(in_.id);
    out_.createdAt = inTime(ctx, in_.created_USCOREat);
    out_.updatedAt = inTime(ctx, in_.updated_USCOREat);
    out_.name = in(in_.name);
    out_.email = in(in_.email);
    out_.phone = in(in_.phone);
    out_.dateOfBirth = in(in_.date_USCOREof_USCOREbirth);
    out_.address = in(in_.address);
    out_.segment = inEnum(ctx, in_.segment, soap_bank__CustomerSegment2s);
    out_.kycStatus = inEnum(ctx, in_.kyc_USCOREstatus, soap_bank__CustomerKycStatus2s);
    out_.riskScore = inId(in_.risk_USCOREscore);
    return out_;
}

bank__Customer* toSoap(Arena& arena, struct ::soap* ctx, const Customer& in_) {
    bank__Customer* out_ = arena.make<bank__Customer>();
    // id, created_at, updated_at are set by the server: never sent.
    out_->name = out(arena, in_.name);
    out_->email = out(arena, in_.email);
    out_->phone = out(arena, in_.phone);
    out_->date_USCOREof_USCOREbirth = out(arena, in_.dateOfBirth);
    out_->address = out(arena, in_.address);
    out_->segment = outEnum(arena, ctx, in_.segment, soap_s2bank__CustomerSegment, "segment");
    out_->kyc_USCOREstatus =
        outEnum(arena, ctx, in_.kycStatus, soap_s2bank__CustomerKycStatus, "kyc_status");
    out_->risk_USCOREscore = outId(arena, in_.riskScore);
    return out_;
}

// ---------------------------------------------------------------------------
//  Account
// ---------------------------------------------------------------------------

Account toDto(struct ::soap* ctx, const bank__Account& in_) {
    Account out_;
    out_.id = inId(in_.id);
    out_.createdAt = inTime(ctx, in_.created_USCOREat);
    out_.updatedAt = inTime(ctx, in_.updated_USCOREat);
    out_.number = in(in_.number);
    out_.iban = in(in_.iban);
    out_.customerId = inId(in_.customer_USCOREid);
    out_.type = inEnum(ctx, in_.type, soap_bank__AccountType2s);
    out_.nickname = in(in_.nickname);
    out_.currency = in(in_.currency);
    out_.balance = in(in_.balance);
    out_.available = in(in_.available);
    out_.creditLimit = in(in_.credit_USCORElimit);
    out_.interestRate = in(in_.interest_USCORErate);
    out_.status = inEnum(ctx, in_.status, soap_bank__AccountStatus2s);
    out_.openedAt = in(in_.opened_USCOREat);
    return out_;
}

bank__Account* toSoap(Arena& arena, struct ::soap* ctx, const Account& in_) {
    bank__Account* out_ = arena.make<bank__Account>();
    // number and iban are set by the server: never sent.
    out_->customer_USCOREid = outId(arena, in_.customerId);
    out_->type = outEnum(arena, ctx, in_.type, soap_s2bank__AccountType, "type");
    out_->nickname = out(arena, in_.nickname);
    out_->currency = out(arena, in_.currency);
    out_->balance = out(arena, in_.balance);
    out_->available = out(arena, in_.available);
    out_->credit_USCORElimit = out(arena, in_.creditLimit);
    out_->interest_USCORErate = out(arena, in_.interestRate);
    out_->status = outEnum(arena, ctx, in_.status, soap_s2bank__AccountStatus, "status");
    out_->opened_USCOREat = out(arena, in_.openedAt);
    return out_;
}

// ---------------------------------------------------------------------------
//  Card
// ---------------------------------------------------------------------------

Card toDto(struct ::soap* ctx, const bank__Card& in_) {
    Card out_;
    out_.id = inId(in_.id);
    out_.createdAt = inTime(ctx, in_.created_USCOREat);
    out_.updatedAt = inTime(ctx, in_.updated_USCOREat);
    out_.accountId = inId(in_.account_USCOREid);
    out_.customerId = inId(in_.customer_USCOREid);
    out_.brand = inEnum(ctx, in_.brand, soap_bank__CardBrand2s);
    out_.type = inEnum(ctx, in_.type, soap_bank__CardType2s);
    out_.maskedNumber = in(in_.masked_USCOREnumber);
    out_.last4 = in(in_.last4);
    out_.holderName = in(in_.holder_USCOREname);
    out_.expires = in(in_.expires);
    out_.status = inEnum(ctx, in_.status, soap_bank__CardStatus2s);
    out_.contactless = in(in_.contactless);
    out_.dailyLimit = in(in_.daily_USCORElimit);
    return out_;
}

bank__Card* toSoap(Arena& arena, struct ::soap* ctx, const Card& in_) {
    bank__Card* out_ = arena.make<bank__Card>();
    // masked_number and last4 are set by the server: never sent.
    out_->account_USCOREid = outId(arena, in_.accountId);
    out_->customer_USCOREid = outId(arena, in_.customerId);
    out_->brand = outEnum(arena, ctx, in_.brand, soap_s2bank__CardBrand, "brand");
    out_->type = outEnum(arena, ctx, in_.type, soap_s2bank__CardType, "type");
    out_->holder_USCOREname = out(arena, in_.holderName);
    out_->expires = out(arena, in_.expires);
    out_->status = outEnum(arena, ctx, in_.status, soap_s2bank__CardStatus, "status");
    out_->contactless = out(arena, in_.contactless);
    out_->daily_USCORElimit = out(arena, in_.dailyLimit);
    return out_;
}

// ---------------------------------------------------------------------------
//  Transaction
// ---------------------------------------------------------------------------

Transaction toDto(struct ::soap* ctx, const bank__Transaction& in_) {
    Transaction out_;
    out_.id = inId(in_.id);
    out_.createdAt = inTime(ctx, in_.created_USCOREat);
    out_.updatedAt = inTime(ctx, in_.updated_USCOREat);
    out_.accountId = inId(in_.account_USCOREid);
    out_.reference = in(in_.reference);
    out_.type = inEnum(ctx, in_.type, soap_bank__TransactionType2s);
    out_.amount = in(in_.amount);
    out_.currency = in(in_.currency);
    out_.balanceAfter = in(in_.balance_USCOREafter);
    out_.description = in(in_.description);
    out_.merchant = in(in_.merchant);
    out_.category = inEnum(ctx, in_.category, soap_bank__TransactionCategory2s);
    out_.status = inEnum(ctx, in_.status, soap_bank__TransactionStatus2s);
    out_.cardId = inId(in_.card_USCOREid);
    out_.counterparty = in(in_.counterparty);
    out_.bookedAt = inTime(ctx, in_.booked_USCOREat);
    out_.valueDate = in(in_.value_USCOREdate);
    return out_;
}

bank__Transaction* toSoap(Arena& arena, struct ::soap* ctx, const Transaction& in_) {
    bank__Transaction* out_ = arena.make<bank__Transaction>();
    // reference and balance_after are set by the server: never sent.
    out_->account_USCOREid = outId(arena, in_.accountId);
    out_->type = outEnum(arena, ctx, in_.type, soap_s2bank__TransactionType, "type");
    out_->amount = out(arena, in_.amount);
    out_->currency = out(arena, in_.currency);
    out_->description = out(arena, in_.description);
    out_->merchant = out(arena, in_.merchant);
    out_->category =
        outEnum(arena, ctx, in_.category, soap_s2bank__TransactionCategory, "category");
    out_->status = outEnum(arena, ctx, in_.status, soap_s2bank__TransactionStatus, "status");
    out_->card_USCOREid = outId(arena, in_.cardId);
    out_->counterparty = out(arena, in_.counterparty);
    out_->booked_USCOREat = outTime(arena, ctx, in_.bookedAt, "booked_at");
    out_->value_USCOREdate = out(arena, in_.valueDate);
    return out_;
}

// ---------------------------------------------------------------------------
//  Transfer
// ---------------------------------------------------------------------------

Transfer toDto(struct ::soap* ctx, const bank__Transfer& in_) {
    Transfer out_;
    out_.id = inId(in_.id);
    out_.createdAt = inTime(ctx, in_.created_USCOREat);
    out_.updatedAt = inTime(ctx, in_.updated_USCOREat);
    out_.fromAccountId = inId(in_.from_USCOREaccount_USCOREid);
    out_.toAccountId = inId(in_.to_USCOREaccount_USCOREid);
    out_.amount = in(in_.amount);
    out_.currency = in(in_.currency);
    out_.description = in(in_.description);
    out_.status = inEnum(ctx, in_.status, soap_bank__TransferStatus2s);
    out_.debitTransactionId = inId(in_.debit_USCOREtransaction_USCOREid);
    out_.creditTransactionId = inId(in_.credit_USCOREtransaction_USCOREid);
    out_.scheduledFor = in(in_.scheduled_USCOREfor);
    out_.executedAt = inTime(ctx, in_.executed_USCOREat);
    return out_;
}

bank__Transfer* toSoap(Arena& arena, struct ::soap* ctx, const Transfer& in_) {
    bank__Transfer* out_ = arena.make<bank__Transfer>();
    // status and the transaction ids are set by the server: never sent.
    out_->from_USCOREaccount_USCOREid = outId(arena, in_.fromAccountId);
    out_->to_USCOREaccount_USCOREid = outId(arena, in_.toAccountId);
    out_->amount = out(arena, in_.amount);
    out_->currency = out(arena, in_.currency);
    out_->description = out(arena, in_.description);
    out_->scheduled_USCOREfor = out(arena, in_.scheduledFor);
    out_->executed_USCOREat = outTime(arena, ctx, in_.executedAt, "executed_at");
    return out_;
}

// ---------------------------------------------------------------------------
//  FxRate
// ---------------------------------------------------------------------------

FxRate toDto(struct ::soap* ctx, const bank__FxRate& in_) {
    FxRate out_;
    out_.id = inId(in_.id);
    out_.createdAt = inTime(ctx, in_.created_USCOREat);
    out_.updatedAt = inTime(ctx, in_.updated_USCOREat);
    out_.pair = in(in_.pair);
    out_.base = in(in_.base);
    out_.quote = in(in_.quote);
    out_.rate = in(in_.rate);
    out_.bid = in(in_.bid);
    out_.ask = in(in_.ask);
    out_.change24hPct = in(in_.change_USCORE24h_USCOREpct);
    out_.asOf = inTime(ctx, in_.as_USCOREof);
    return out_;
}

bank__FxRate* toSoap(Arena& arena, struct ::soap* ctx, const FxRate& in_) {
    bank__FxRate* out_ = arena.make<bank__FxRate>();
    out_->pair = out(arena, in_.pair);
    out_->base = out(arena, in_.base);
    out_->quote = out(arena, in_.quote);
    out_->rate = out(arena, in_.rate);
    out_->bid = out(arena, in_.bid);
    out_->ask = out(arena, in_.ask);
    out_->change_USCORE24h_USCOREpct = out(arena, in_.change24hPct);
    out_->as_USCOREof = outTime(arena, ctx, in_.asOf, "as_of");
    return out_;
}

} // namespace soap
} // namespace bank
