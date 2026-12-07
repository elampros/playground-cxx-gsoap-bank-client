// FakeGateway.hpp - an in-memory BankGateway for tests.
//
// Records what was asked of it (the last list query, every create), and
// answers from records the test put in. Listing ignores filters on purpose:
// tests check the query the services built, not a re-implementation of the
// service's filtering.
#ifndef BANK_TESTS_FAKE_GATEWAY_HPP
#define BANK_TESTS_FAKE_GATEWAY_HPP

#include <map>
#include <utility>
#include <sstream>
#include <vector>

#include "bank/BankGateway.hpp"
#include "bank/Error.hpp"

namespace bank {
namespace test {

template <class T>
class FakeEntityGateway : public EntityGateway<T> {
public:
    FakeEntityGateway() : nextId_(1000), listCalls(0) {}

    void put(const T& record) { records_[*record.id] = record; }

    Page<T> list(const ListQuery& query) {
        ++listCalls;
        lastQuery = query;
        Page<T> page;
        const int limit = query.limit.valueOr(20);
        const int number = query.page.valueOr(1);
        page.page = number;
        page.limit = limit;
        page.total = static_cast<int>(records_.size());
        page.pages = (page.total + limit - 1) / limit;
        int index = 0;
        for (typename std::map<Id, T>::const_iterator it = records_.begin(); it != records_.end();
             ++it, ++index) {
            if (index >= (number - 1) * limit && index < number * limit) {
                page.items.push_back(it->second);
            }
        }
        return page;
    }

    T get(Id id) {
        typename std::map<Id, T>::const_iterator found = records_.find(id);
        if (found == records_.end()) {
            std::ostringstream message;
            message << "record " << id << " does not exist.";
            throw NotFoundError("not_found", message.str());
        }
        return found->second;
    }

    T create(const T& entity) {
        created.push_back(entity);
        T stored = entity;
        stored.id = ++nextId_;
        put(stored);
        return stored;
    }

    /// Records what was sent; the stored record becomes what was sent (the
    /// fake does not merge), which is all the tests need.
    T update(Id id, const T& changes) {
        get(id);
        updated.push_back(std::make_pair(id, changes));
        T stored = changes;
        stored.id = id;
        put(stored);
        return stored;
    }

    T remove(Id id) {
        T old = get(id);
        records_.erase(id);
        removed.push_back(id);
        return old;
    }

    ListQuery lastQuery;
    std::vector<T> created;
    std::vector<std::pair<Id, T> > updated;
    std::vector<Id> removed;

private:
    std::map<Id, T> records_;
    Id nextId_;

public:
    int listCalls;
};

class FakeGateway : public BankGateway {
public:
    FakeGateway() : resets(0) {}

    EntityGateway<Customer>& customers() { return customerStore; }
    EntityGateway<Account>& accounts() { return accountStore; }
    EntityGateway<Card>& cards() { return cardStore; }
    EntityGateway<Transaction>& transactions() { return transactionStore; }
    EntityGateway<Transfer>& transfers() { return transferStore; }
    EntityGateway<FxRate>& fxRates() { return fxStore; }

    SessionInfo session() const {
        SessionInfo info;
        info.writes = static_cast<int>(customerStore.created.size() + accountStore.created.size() +
                                       transferStore.created.size());
        info.active = info.writes > 0;
        return info;
    }
    void resetSession() { ++resets; }

    FakeEntityGateway<Customer> customerStore;
    FakeEntityGateway<Account> accountStore;
    FakeEntityGateway<Card> cardStore;
    FakeEntityGateway<Transaction> transactionStore;
    FakeEntityGateway<Transfer> transferStore;
    FakeEntityGateway<FxRate> fxStore;
    int resets;
};

inline Account account(Id id, const std::string& currency, double available,
                       const std::string& status = "active") {
    Account a;
    a.id = id;
    a.currency = currency;
    a.balance = available;
    a.available = available;
    a.status = status;
    std::ostringstream number;
    number << "SH-" << id;
    a.number = number.str();
    return a;
}

} // namespace test
} // namespace bank

#endif
