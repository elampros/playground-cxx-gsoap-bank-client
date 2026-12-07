#ifndef BANK_SERVICES_CUSTOMER_SERVICE_HPP
#define BANK_SERVICES_CUSTOMER_SERVICE_HPP

#include "bank/services/Catalog.hpp"

namespace bank {
namespace services {

class CustomerService : public Catalog<Customer> {
public:
    explicit CustomerService(BankGateway& gateway)
        : Catalog<Customer>(gateway.customers()), accounts_(gateway.accounts()) {}

    /// Checks the draft (name and email required, enumerations known, date of
    /// birth as YYYY-MM-DD) and creates the customer. Server-set fields in the
    /// draft are ignored.
    Customer create(const Customer& draft);

    /// The customer's accounts, one page at a time.
    Page<Account> accountsOf(Id customerId, const ListQuery& query = ListQuery());

private:
    EntityGateway<Account>& accounts_;
};

} // namespace services
} // namespace bank

#endif
