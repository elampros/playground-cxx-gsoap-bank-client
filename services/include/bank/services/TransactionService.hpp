#ifndef BANK_SERVICES_TRANSACTION_SERVICE_HPP
#define BANK_SERVICES_TRANSACTION_SERVICE_HPP

#include "bank/Clock.hpp"
#include "bank/services/Catalog.hpp"

namespace bank {
namespace services {

class TransactionService : public Catalog<Transaction> {
public:
    TransactionService(BankGateway& gateway, const Clock& clock)
        : Catalog<Transaction>(gateway.transactions()),
          accounts_(gateway.accounts()),
          cards_(gateway.cards()),
          clock_(clock) {}

    /// Records a movement on an active account. Account, type and a non-zero
    /// amount are required; the currency is the account's; booked_at defaults
    /// to now; a card, if given, must be on the account. Posted unless the
    /// draft says pending.
    Transaction record(const Transaction& draft);

    /// Changes the description, merchant or category. Amounts, accounts and
    /// dates are history: reverse the transaction instead.
    Transaction update(Id id, const Transaction& changes);

    /// Marks a posted transaction reversed.
    Transaction reverse(Id id);

    /// Deletes a pending transaction. Posted ones are history: reverse them.
    Transaction remove(Id id);

private:
    EntityGateway<Account>& accounts_;
    EntityGateway<Card>& cards_;
    Clock clock_;
};

} // namespace services
} // namespace bank

#endif
