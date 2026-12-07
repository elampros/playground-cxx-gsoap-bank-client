#include "bank/cli/Views.hpp"

namespace bank {
namespace cli {

// ---------------------------------------------------------------------------
const char* View<Customer>::singular() { return "customer"; }
const char* View<Customer>::plural() { return "customers"; }

std::vector<Column<Customer> > View<Customer>::columns() {
    std::vector<Column<Customer> > c;
    c.push_back(right<Customer>("id", 6, [](const Customer& r) { return number(r.id); }));
    c.push_back(left<Customer>("name", 24, [](const Customer& r) { return text(r.name); }));
    c.push_back(left<Customer>("email", 30, [](const Customer& r) { return text(r.email); }));
    c.push_back(left<Customer>("segment", 9, [](const Customer& r) { return text(r.segment); }));
    c.push_back(left<Customer>("kyc", 9, [](const Customer& r) { return text(r.kycStatus); }));
    c.push_back(right<Customer>("risk", 4, [](const Customer& r) { return number(r.riskScore); }));
    return c;
}

std::vector<DetailLine> View<Customer>::details(const Customer& r) {
    std::vector<DetailLine> d;
    d.push_back(DetailLine("id", number(r.id)));
    d.push_back(DetailLine("name", text(r.name)));
    d.push_back(DetailLine("email", text(r.email)));
    d.push_back(DetailLine("phone", text(r.phone)));
    d.push_back(DetailLine("date of birth", text(r.dateOfBirth)));
    d.push_back(DetailLine("address", text(r.address)));
    d.push_back(DetailLine("segment", text(r.segment)));
    d.push_back(DetailLine("kyc status", text(r.kycStatus)));
    d.push_back(DetailLine("risk score", number(r.riskScore)));
    d.push_back(DetailLine("created", shortTime(r.createdAt)));
    d.push_back(DetailLine("updated", shortTime(r.updatedAt)));
    return d;
}

// ---------------------------------------------------------------------------
const char* View<Account>::singular() { return "account"; }
const char* View<Account>::plural() { return "accounts"; }

std::vector<Column<Account> > View<Account>::columns() {
    std::vector<Column<Account> > c;
    c.push_back(right<Account>("id", 6, [](const Account& r) { return number(r.id); }));
    c.push_back(left<Account>("number", 19, [](const Account& r) { return text(r.number); }));
    c.push_back(right<Account>("cust", 5, [](const Account& r) { return number(r.customerId); }));
    c.push_back(left<Account>("type", 8, [](const Account& r) { return text(r.type); }));
    c.push_back(left<Account>("nickname", 16, [](const Account& r) { return text(r.nickname); }));
    c.push_back(right<Account>("balance", 16, [](const Account& r) { return money(r.balance, r.currency); }));
    c.push_back(right<Account>("available", 16, [](const Account& r) { return money(r.available, r.currency); }));
    c.push_back(left<Account>("status", 7, [](const Account& r) { return text(r.status); }));
    return c;
}

std::vector<DetailLine> View<Account>::details(const Account& r) {
    std::vector<DetailLine> d;
    d.push_back(DetailLine("id", number(r.id)));
    d.push_back(DetailLine("number", text(r.number)));
    d.push_back(DetailLine("iban", text(r.iban)));
    d.push_back(DetailLine("customer id", number(r.customerId)));
    d.push_back(DetailLine("type", text(r.type)));
    d.push_back(DetailLine("nickname", text(r.nickname)));
    d.push_back(DetailLine("currency", text(r.currency)));
    d.push_back(DetailLine("balance", money(r.balance, r.currency)));
    d.push_back(DetailLine("available", money(r.available, r.currency)));
    d.push_back(DetailLine("credit limit", money(r.creditLimit, r.currency)));
    d.push_back(DetailLine("interest rate %", decimal(r.interestRate, 2)));
    d.push_back(DetailLine("status", text(r.status)));
    d.push_back(DetailLine("opened", text(r.openedAt)));
    d.push_back(DetailLine("created", shortTime(r.createdAt)));
    d.push_back(DetailLine("updated", shortTime(r.updatedAt)));
    return d;
}

// ---------------------------------------------------------------------------
const char* View<Card>::singular() { return "card"; }
const char* View<Card>::plural() { return "cards"; }

std::vector<Column<Card> > View<Card>::columns() {
    std::vector<Column<Card> > c;
    c.push_back(right<Card>("id", 6, [](const Card& r) { return number(r.id); }));
    c.push_back(right<Card>("acct", 5, [](const Card& r) { return number(r.accountId); }));
    c.push_back(left<Card>("number", 19, [](const Card& r) { return text(r.maskedNumber); }));
    c.push_back(left<Card>("brand", 10, [](const Card& r) { return text(r.brand); }));
    c.push_back(left<Card>("type", 7, [](const Card& r) { return text(r.type); }));
    c.push_back(left<Card>("holder", 22, [](const Card& r) { return text(r.holderName); }));
    c.push_back(left<Card>("expires", 7, [](const Card& r) { return text(r.expires); }));
    c.push_back(left<Card>("status", 7, [](const Card& r) { return text(r.status); }));
    return c;
}

std::vector<DetailLine> View<Card>::details(const Card& r) {
    std::vector<DetailLine> d;
    d.push_back(DetailLine("id", number(r.id)));
    d.push_back(DetailLine("account id", number(r.accountId)));
    d.push_back(DetailLine("customer id", number(r.customerId)));
    d.push_back(DetailLine("number", text(r.maskedNumber)));
    d.push_back(DetailLine("last 4", text(r.last4)));
    d.push_back(DetailLine("brand", text(r.brand)));
    d.push_back(DetailLine("type", text(r.type)));
    d.push_back(DetailLine("holder", text(r.holderName)));
    d.push_back(DetailLine("expires", text(r.expires)));
    d.push_back(DetailLine("status", text(r.status)));
    d.push_back(DetailLine("contactless", flag(r.contactless)));
    d.push_back(DetailLine("daily limit", money(r.dailyLimit)));
    d.push_back(DetailLine("created", shortTime(r.createdAt)));
    return d;
}

// ---------------------------------------------------------------------------
const char* View<Transaction>::singular() { return "transaction"; }
const char* View<Transaction>::plural() { return "transactions"; }

std::vector<Column<Transaction> > View<Transaction>::columns() {
    std::vector<Column<Transaction> > c;
    c.push_back(right<Transaction>("id", 6, [](const Transaction& r) { return number(r.id); }));
    c.push_back(left<Transaction>("booked", 16, [](const Transaction& r) { return shortTime(r.bookedAt); }));
    c.push_back(right<Transaction>("acct", 5, [](const Transaction& r) { return number(r.accountId); }));
    c.push_back(left<Transaction>("type", 10, [](const Transaction& r) { return text(r.type); }));
    c.push_back(right<Transaction>("amount", 15, [](const Transaction& r) { return money(r.amount, r.currency); }));
    c.push_back(left<Transaction>("description", 28, [](const Transaction& r) {
        return r.merchant ? *r.merchant : text(r.description);
    }));
    c.push_back(left<Transaction>("category", 13, [](const Transaction& r) { return text(r.category); }));
    c.push_back(left<Transaction>("status", 8, [](const Transaction& r) { return text(r.status); }));
    return c;
}

std::vector<DetailLine> View<Transaction>::details(const Transaction& r) {
    std::vector<DetailLine> d;
    d.push_back(DetailLine("id", number(r.id)));
    d.push_back(DetailLine("reference", text(r.reference)));
    d.push_back(DetailLine("account id", number(r.accountId)));
    d.push_back(DetailLine("card id", number(r.cardId)));
    d.push_back(DetailLine("type", text(r.type)));
    d.push_back(DetailLine("amount", money(r.amount, r.currency)));
    d.push_back(DetailLine("balance after", money(r.balanceAfter, r.currency)));
    d.push_back(DetailLine("description", text(r.description)));
    d.push_back(DetailLine("merchant", text(r.merchant)));
    d.push_back(DetailLine("category", text(r.category)));
    d.push_back(DetailLine("status", text(r.status)));
    d.push_back(DetailLine("counterparty", text(r.counterparty)));
    d.push_back(DetailLine("booked", shortTime(r.bookedAt)));
    d.push_back(DetailLine("value date", text(r.valueDate)));
    return d;
}

// ---------------------------------------------------------------------------
const char* View<Transfer>::singular() { return "transfer"; }
const char* View<Transfer>::plural() { return "transfers"; }

std::vector<Column<Transfer> > View<Transfer>::columns() {
    std::vector<Column<Transfer> > c;
    c.push_back(right<Transfer>("id", 6, [](const Transfer& r) { return number(r.id); }));
    c.push_back(left<Transfer>("created", 16, [](const Transfer& r) { return shortTime(r.createdAt); }));
    c.push_back(right<Transfer>("from", 5, [](const Transfer& r) { return number(r.fromAccountId); }));
    c.push_back(right<Transfer>("to", 5, [](const Transfer& r) { return number(r.toAccountId); }));
    c.push_back(right<Transfer>("amount", 15, [](const Transfer& r) { return money(r.amount, r.currency); }));
    c.push_back(left<Transfer>("description", 28, [](const Transfer& r) { return text(r.description); }));
    c.push_back(left<Transfer>("status", 9, [](const Transfer& r) { return text(r.status); }));
    return c;
}

std::vector<DetailLine> View<Transfer>::details(const Transfer& r) {
    std::vector<DetailLine> d;
    d.push_back(DetailLine("id", number(r.id)));
    d.push_back(DetailLine("from account", number(r.fromAccountId)));
    d.push_back(DetailLine("to account", number(r.toAccountId)));
    d.push_back(DetailLine("amount", money(r.amount, r.currency)));
    d.push_back(DetailLine("description", text(r.description)));
    d.push_back(DetailLine("status", text(r.status)));
    d.push_back(DetailLine("debit transaction", number(r.debitTransactionId)));
    d.push_back(DetailLine("credit transaction", number(r.creditTransactionId)));
    d.push_back(DetailLine("scheduled for", text(r.scheduledFor)));
    d.push_back(DetailLine("executed", shortTime(r.executedAt)));
    d.push_back(DetailLine("created", shortTime(r.createdAt)));
    return d;
}

// ---------------------------------------------------------------------------
const char* View<FxRate>::singular() { return "FX rate"; }
const char* View<FxRate>::plural() { return "FX rates"; }

std::vector<Column<FxRate> > View<FxRate>::columns() {
    std::vector<Column<FxRate> > c;
    c.push_back(right<FxRate>("id", 4, [](const FxRate& r) { return number(r.id); }));
    c.push_back(left<FxRate>("pair", 8, [](const FxRate& r) { return text(r.pair); }));
    c.push_back(right<FxRate>("rate", 10, [](const FxRate& r) { return decimal(r.rate, 4); }));
    c.push_back(right<FxRate>("bid", 10, [](const FxRate& r) { return decimal(r.bid, 4); }));
    c.push_back(right<FxRate>("ask", 10, [](const FxRate& r) { return decimal(r.ask, 4); }));
    c.push_back(right<FxRate>("24h %", 7, [](const FxRate& r) { return decimal(r.change24hPct, 2); }));
    c.push_back(left<FxRate>("as of", 16, [](const FxRate& r) { return shortTime(r.asOf); }));
    return c;
}

std::vector<DetailLine> View<FxRate>::details(const FxRate& r) {
    std::vector<DetailLine> d;
    d.push_back(DetailLine("id", number(r.id)));
    d.push_back(DetailLine("pair", text(r.pair)));
    d.push_back(DetailLine("base", text(r.base)));
    d.push_back(DetailLine("quote", text(r.quote)));
    d.push_back(DetailLine("rate", decimal(r.rate, 6)));
    d.push_back(DetailLine("bid", decimal(r.bid, 6)));
    d.push_back(DetailLine("ask", decimal(r.ask, 6)));
    d.push_back(DetailLine("change 24h %", decimal(r.change24hPct, 2)));
    d.push_back(DetailLine("as of", shortTime(r.asOf)));
    return d;
}

} // namespace cli
} // namespace bank
