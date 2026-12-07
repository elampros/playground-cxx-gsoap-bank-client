#ifndef BANK_SERVICES_CARD_SERVICE_HPP
#define BANK_SERVICES_CARD_SERVICE_HPP

#include "bank/Clock.hpp"
#include "bank/services/Catalog.hpp"

namespace bank {
namespace services {

class CardService : public Catalog<Card> {
public:
    CardService(BankGateway& gateway, const Clock& clock)
        : Catalog<Card>(gateway.cards()),
          accounts_(gateway.accounts()),
          customers_(gateway.customers()),
          clock_(clock) {}

    /// Issues a card on an account to the customer who holds it. Brand and
    /// type are required; a credit card needs a credit account. Unless given,
    /// the holder is the customer's name in capitals, the card expires in four
    /// years (MM/YY), is contactless and active.
    Card issue(const Card& draft);

    /// Changes status, daily limit, contactless or holder name. A lost or
    /// expired card cannot be made active again: issue a new one.
    Card update(Id id, const Card& changes);

    /// Deletes a card that is not active (block it first).
    Card remove(Id id);

private:
    EntityGateway<Account>& accounts_;
    EntityGateway<Customer>& customers_;
    Clock clock_;
};

/// True for MM/YY with a real month.
bool isCardExpiry(const std::string& text);

} // namespace services
} // namespace bank

#endif
