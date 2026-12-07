#ifndef BANK_SERVICES_TRANSFER_SERVICE_HPP
#define BANK_SERVICES_TRANSFER_SERVICE_HPP

#include <string>

#include "bank/services/Catalog.hpp"

namespace bank {
namespace services {

/// What the user asks for: move `amount` from one account to another.
struct TransferRequest {
    Id fromAccountId;
    Id toAccountId;
    double amount;
    Nullable<std::string> description;

    TransferRequest() : fromAccountId(0), toAccountId(0), amount(0) {}
};

class TransferService : public Catalog<Transfer> {
public:
    explicit TransferService(BankGateway& gateway)
        : Catalog<Transfer>(gateway.transfers()), accounts_(gateway.accounts()) {}

    /// Checks the request, then the two accounts (both active, same currency,
    /// enough available), then makes the transfer. A refusal we can foresee
    /// is a PreconditionError raised before anything is sent.
    Transfer transfer(const TransferRequest& request);

    /// Changes the description, the only part of a transfer that is not money.
    Transfer update(Id id, const Transfer& changes);

    /// Deletes a pending or failed transfer. A completed one moved money: it
    /// stays.
    Transfer remove(Id id);

private:
    EntityGateway<Account>& accounts_;
};

} // namespace services
} // namespace bank

#endif
