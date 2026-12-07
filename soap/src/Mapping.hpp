// Mapping.hpp - generated gSOAP types <-> our DTOs. Internal to bank_soap.
//
// Direction "in" (toDto) copies everything out of the gSOAP context, so the
// context can be cleaned right after: no DTO points into gSOAP memory.
// Direction "out" (toSoap) builds request objects whose members live in an
// Arena we own for the duration of one call; gSOAP never owns them.
#ifndef BANK_SOAP_MAPPING_HPP
#define BANK_SOAP_MAPPING_HPP

#include <memory>
#include <vector>

#include "bank/Dto.hpp"
#include "soapH.h"

namespace bank {
namespace soap {

/// Owns the objects a request points to, until the call is over.
class Arena {
public:
    template <class T>
    T* make() {
        std::shared_ptr<T> object = std::make_shared<T>();
        owned_.push_back(object);
        return object.get();
    }

    template <class T>
    T* make(const T& value) {
        std::shared_ptr<T> object = std::make_shared<T>(value);
        owned_.push_back(object);
        return object.get();
    }

private:
    std::vector<std::shared_ptr<void> > owned_;
};

Customer toDto(struct ::soap* ctx, const bank__Customer& in);
Account toDto(struct ::soap* ctx, const bank__Account& in);
Card toDto(struct ::soap* ctx, const bank__Card& in);
Transaction toDto(struct ::soap* ctx, const bank__Transaction& in);
Transfer toDto(struct ::soap* ctx, const bank__Transfer& in);
FxRate toDto(struct ::soap* ctx, const bank__FxRate& in);

/// Throws ValidationError for a value the wire cannot carry (an enumeration
/// value the service does not know, a date-time that is not ISO 8601).
bank__Customer* toSoap(Arena& arena, struct ::soap* ctx, const Customer& in);
bank__Account* toSoap(Arena& arena, struct ::soap* ctx, const Account& in);
bank__Card* toSoap(Arena& arena, struct ::soap* ctx, const Card& in);
bank__Transaction* toSoap(Arena& arena, struct ::soap* ctx, const Transaction& in);
bank__Transfer* toSoap(Arena& arena, struct ::soap* ctx, const Transfer& in);
bank__FxRate* toSoap(Arena& arena, struct ::soap* ctx, const FxRate& in);

/// Fills the paging/sorting/filter part every List request shares.
template <class ListRequest>
void fillListRequest(Arena& arena, const ListQuery& query, ListRequest& request) {
    if (query.page)   { request.page = arena.make<int>(*query.page); }
    if (query.limit)  { request.limit = arena.make<int>(*query.limit); }
    if (query.sort)   { request.sort = arena.make<std::string>(*query.sort); }
    if (query.search) { request.q = arena.make<std::string>(*query.search); }
    for (std::size_t index = 0; index < query.filters.size(); ++index) {
        bank__Filter* filter = arena.make<bank__Filter>();
        filter->field = query.filters[index].field;
        if (query.filters[index].value) {
            filter->value = arena.make<std::string>(*query.filters[index].value);
        }
        request.filter.push_back(filter);
    }
}

} // namespace soap
} // namespace bank

#endif // BANK_SOAP_MAPPING_HPP
