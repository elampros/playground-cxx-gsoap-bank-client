#ifndef BANK_SERVICES_ACCOUNT_SERVICE_HPP
#define BANK_SERVICES_ACCOUNT_SERVICE_HPP

#include "bank/Clock.hpp"
#include "bank/services/Catalog.hpp"

namespace bank {
namespace services {

class AccountService : public Catalog<Account> {
public:
    AccountService(BankGateway& gateway, const Clock& clock)
        : Catalog<Account>(gateway.accounts()),
          transactions_(gateway.transactions()),
          cards_(gateway.cards()),
          clock_(clock) {}

    /// Checks the draft (customer and type required, currency as a three
    /// letter ISO code) and opens the account: active, opened today, with a
    /// zero balance (available = the credit limit on a credit account). The
    /// test service does not set these itself, and an account without them
    /// cannot take part in a transfer.
    Account open(const Account& draft);

    /// Changes what an account holder may change: nickname, status, interest
    /// rate, credit limit (credit accounts). Money moves only through
    /// transactions and transfers, so balances are refused here. A closed
    /// account cannot change, and an account closes only at a zero balance.
    Account update(Id id, const Account& changes);

    /// Deletes a closed account that has no cards; PreconditionError or
    /// ConflictError otherwise.
    Account remove(Id id);

    /// The account's transactions, newest first unless the query sorts.
    Page<Transaction> transactionsOf(Id accountId, const ListQuery& query = ListQuery());

    /// The cards on the account.
    Page<Card> cardsOf(Id accountId, const ListQuery& query = ListQuery());

private:
    EntityGateway<Transaction>& transactions_;
    EntityGateway<Card>& cards_;
    Clock clock_;
};

/// The account's number, or "account <id>" while it has none.
std::string accountLabel(const Account& account);

} // namespace services
} // namespace bank

#endif
