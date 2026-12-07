// bank/BankGateway.hpp - the boundary between our code and the bank service.
//
// Services talk to the bank only through this interface. The production
// implementation speaks SOAP (bank/soap/SoapGateway.hpp, in the bank_soap
// library); tests use an in-memory fake. Nothing here knows about SOAP.
//
// Every record kind has the same five operations, so they share one
// interface, EntityGateway<T>. Every operation either returns what the service
// answered or throws a bank::Error.
#ifndef BANK_BANK_GATEWAY_HPP
#define BANK_BANK_GATEWAY_HPP

#include "bank/Dto.hpp"

namespace bank {

template <class Entity>
class EntityGateway {
public:
    typedef Entity value_type;

    virtual ~EntityGateway() {}

    virtual Page<Entity> list(const ListQuery& query) = 0;
    virtual Entity get(Id id) = 0;
    /// Sends only the fields that are present; returns the record as stored.
    virtual Entity create(const Entity& entity) = 0;
    /// Sends only the fields that are present; returns the record as stored.
    virtual Entity update(Id id, const Entity& changes) = 0;
    /// Returns the record as it was before it was deleted.
    virtual Entity remove(Id id) = 0;
};

/// What the gateway knows about the server-side session that holds our writes.
///
/// The test service keeps writes only in a session token that each answer
/// carries and each request must send back. The gateway does that on its own;
/// this is for showing it to the user, and for starting over.
struct SessionInfo {
    bool active;          // a token is held: earlier writes are visible
    int writes;           // writes made since the session began

    SessionInfo() : active(false), writes(0) {}
};

class BankGateway {
public:
    virtual ~BankGateway() {}

    virtual EntityGateway<Customer>& customers() = 0;
    virtual EntityGateway<Account>& accounts() = 0;
    virtual EntityGateway<Card>& cards() = 0;
    virtual EntityGateway<Transaction>& transactions() = 0;
    virtual EntityGateway<Transfer>& transfers() = 0;
    virtual EntityGateway<FxRate>& fxRates() = 0;

    virtual SessionInfo session() const = 0;
    /// Forgets the session token: the next call sees the pristine data.
    virtual void resetSession() = 0;
};

} // namespace bank

#endif // BANK_BANK_GATEWAY_HPP
