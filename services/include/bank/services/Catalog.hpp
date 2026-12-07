// bank/services/Catalog.hpp - browsing one kind of record.
//
// Every service can list and fetch its records the same way; this is that
// shared part. It adds what the gateway leaves to callers: sane paging
// defaults and argument checks, so a bad page number is our error message,
// not a round trip.
#ifndef BANK_SERVICES_CATALOG_HPP
#define BANK_SERVICES_CATALOG_HPP

#include "bank/BankGateway.hpp"
#include "bank/services/Validation.hpp"

namespace bank {
namespace services {

template <class Entity>
class Catalog {
public:
    static const int kMaxPageSize = 100;

    explicit Catalog(EntityGateway<Entity>& gateway) : gateway_(gateway) {}
    virtual ~Catalog() {}

    Page<Entity> list(const ListQuery& query) const {
        Validator check;
        if (query.page) { check.require(*query.page >= 1, "page", "must be 1 or more"); }
        if (query.limit) {
            check.require(*query.limit >= 1 && *query.limit <= kMaxPageSize, "limit",
                          "must be between 1 and 100");
        }
        for (std::size_t index = 0; index < query.filters.size(); ++index) {
            check.require(!query.filters[index].field.empty(), "filter", "names no field");
        }
        check.throwIfAny("the list query is not valid");
        return gateway_.list(query);
    }

    Entity get(Id id) const {
        requirePositiveId(id, "id");
        return gateway_.get(id);
    }

protected:
    EntityGateway<Entity>& gateway() const { return gateway_; }

private:
    EntityGateway<Entity>& gateway_;
};

} // namespace services
} // namespace bank

#endif // BANK_SERVICES_CATALOG_HPP
