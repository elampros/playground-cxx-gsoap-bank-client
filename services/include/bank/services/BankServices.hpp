// bank/services/BankServices.hpp - every use case, over one gateway.
//
// This is what the CLI is given. It knows neither SOAP nor how the gateway
// was made; tests build it over an in-memory fake.
#ifndef BANK_SERVICES_BANK_SERVICES_HPP
#define BANK_SERVICES_BANK_SERVICES_HPP

#include "bank/Clock.hpp"
#include "bank/services/AccountService.hpp"
#include "bank/services/CardService.hpp"
#include "bank/services/CustomerService.hpp"
#include "bank/services/FxRateService.hpp"
#include "bank/services/TransactionService.hpp"
#include "bank/services/TransferService.hpp"

namespace bank {
namespace services {

class BankServices {
public:
    /// `clock` gives "now" for defaults (booked_at, as_of, card expiry).
    explicit BankServices(BankGateway& gateway, const Clock& clock = systemClock())
        : customers(gateway),
          accounts(gateway, clock),
          cards(gateway, clock),
          transactions(gateway, clock),
          transfers(gateway),
          fxRates(gateway, clock),
          gateway_(gateway) {}

    CustomerService customers;
    AccountService accounts;
    CardService cards;
    TransactionService transactions;
    TransferService transfers;
    FxRateService fxRates;

    SessionInfo session() const { return gateway_.session(); }
    void resetSession() { gateway_.resetSession(); }

private:
    BankGateway& gateway_;
};

} // namespace services
} // namespace bank

#endif
