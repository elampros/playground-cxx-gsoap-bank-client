// bank/services/BankServices.hpp - every use case, over one gateway.
//
// This is what the CLI is given. It knows neither SOAP nor how the gateway
// was made; tests build it over an in-memory fake.
#ifndef BANK_SERVICES_BANK_SERVICES_HPP
#define BANK_SERVICES_BANK_SERVICES_HPP

#include "bank/services/AccountService.hpp"
#include "bank/services/Catalog.hpp"
#include "bank/services/CustomerService.hpp"
#include "bank/services/FxRateService.hpp"
#include "bank/services/TransferService.hpp"

namespace bank {
namespace services {

class BankServices {
public:
    explicit BankServices(BankGateway& gateway)
        : customers(gateway),
          accounts(gateway),
          cards(gateway.cards()),
          transactions(gateway.transactions()),
          transfers(gateway),
          fxRates(gateway),
          gateway_(gateway) {}

    CustomerService customers;
    AccountService accounts;
    Catalog<Card> cards;
    Catalog<Transaction> transactions;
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
