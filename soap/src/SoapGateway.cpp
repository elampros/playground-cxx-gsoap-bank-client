// SoapGateway.cpp - BankGateway over the generated BankSoapProxy.
//
// The 30 operations are five shapes repeated for six record kinds, and the
// generated names follow the WSDL's pattern exactly. So each record kind is
// described once, by a traits struct, and one template implements the five
// operations for all of them.
#include "bank/soap/SoapGateway.hpp"

#include "Mapping.hpp"
#include "SoapClient.hpp"
#include "bank/Error.hpp"

namespace bank {
namespace soap {

namespace {

// Traits for one record kind:
//   Name      the singular, as in GetCustomer / bank__Customer / bank::Customer
//   Plural    as in ListCustomers
//   ListField the list member of ListXResponse (customers, fx_USCORErates, ...)
//   ItemField the vector member of the list type (customer, fx_USCORErate, ...)
//   Field     the record member of the other requests and responses
#define BANK_SOAP_ENTITY(Name, Plural, ListField, ItemField, Field)                              \
    struct Name##Traits {                                                                    \
        typedef ::bank::Name Dto;                                                            \
        typedef bank__##Name Wire;                                                           \
        typedef _bank__List##Plural ListRequest;                                             \
        typedef _bank__List##Plural##Response ListResponse;                                  \
        typedef _bank__Get##Name GetRequest;                                                 \
        typedef _bank__Get##Name##Response GetResponse;                                      \
        typedef _bank__Create##Name CreateRequest;                                           \
        typedef _bank__Create##Name##Response CreateResponse;                                \
        typedef _bank__Update##Name UpdateRequest;                                           \
        typedef _bank__Update##Name##Response UpdateResponse;                                \
        typedef _bank__Delete##Name DeleteRequest;                                           \
        typedef _bank__Delete##Name##Response DeleteResponse;                                \
                                                                                             \
        static const char* listName() { return "List" #Plural; }                             \
        static const char* getName() { return "Get" #Name; }                                 \
        static const char* createName() { return "Create" #Name; }                           \
        static const char* updateName() { return "Update" #Name; }                           \
        static const char* deleteName() { return "Delete" #Name; }                           \
                                                                                             \
        static int list(BankSoapProxy& p, ListRequest* in, ListResponse& out) {              \
            return p.List##Plural(in, out);                                                  \
        }                                                                                    \
        static int get(BankSoapProxy& p, GetRequest* in, GetResponse& out) {                 \
            return p.Get##Name(in, out);                                                     \
        }                                                                                    \
        static int create(BankSoapProxy& p, CreateRequest* in, CreateResponse& out) {        \
            return p.Create##Name(in, out);                                                  \
        }                                                                                    \
        static int update(BankSoapProxy& p, UpdateRequest* in, UpdateResponse& out) {        \
            return p.Update##Name(in, out);                                                  \
        }                                                                                    \
        static int remove(BankSoapProxy& p, DeleteRequest* in, DeleteResponse& out) {        \
            return p.Delete##Name(in, out);                                                  \
        }                                                                                    \
                                                                                             \
        static const std::vector<Wire*>* items(const ListResponse& response) {               \
            return response.ListField != NULL ? &response.ListField->ItemField : NULL;       \
        }                                                                                    \
        template <class Message>                                                             \
        static Wire* record(const Message& message) { return message.Field; }                \
        template <class Message>                                                             \
        static void setRecord(Message& message, Wire* wire) { message.Field = wire; }        \
    };

BANK_SOAP_ENTITY(Customer, Customers, customers, customer, customer)
BANK_SOAP_ENTITY(Account, Accounts, accounts, account, account)
BANK_SOAP_ENTITY(Card, Cards, cards, card, card)
BANK_SOAP_ENTITY(Transaction, Transactions, transactions, transaction, transaction)
BANK_SOAP_ENTITY(Transfer, Transfers, transfers, transfer, transfer)
BANK_SOAP_ENTITY(FxRate, FxRates, fx_USCORErates, fx_USCORErate, fx_USCORErate)

#undef BANK_SOAP_ENTITY

template <class Traits>
class SoapEntityGateway : public EntityGateway<typename Traits::Dto> {
public:
    typedef typename Traits::Dto Dto;
    typedef typename Traits::Wire Wire;

    explicit SoapEntityGateway(SoapClient& client) : client_(client) {}

    Page<Dto> list(const ListQuery& query) {
        Arena arena;
        typename Traits::ListRequest request;
        typename Traits::ListResponse response;
        fillListRequest(arena, query, request);

        Page<Dto> page;
        client_.invoke(
            Traits::listName(), false,
            [&]() { return Traits::list(client_.proxy(), &request, response); },
            [&]() {
                page.page = response.page;
                page.limit = response.limit;
                page.total = response.total;
                page.pages = response.pages;
                const std::vector<Wire*>* items = Traits::items(response);
                if (items == NULL) { return; }
                page.items.reserve(items->size());
                for (std::size_t index = 0; index < items->size(); ++index) {
                    if ((*items)[index] != NULL) {
                        page.items.push_back(toDto(client_.context(), *(*items)[index]));
                    }
                }
            });
        return page;
    }

    Dto get(Id id) {
        typename Traits::GetRequest request;
        typename Traits::GetResponse response;
        request.id = static_cast<LONG64>(id);
        return single(Traits::getName(), false, [&]() {
            return Traits::get(client_.proxy(), &request, response);
        }, response);
    }

    Dto create(const Dto& entity) {
        Arena arena;
        typename Traits::CreateRequest request;
        typename Traits::CreateResponse response;
        Traits::setRecord(request, toSoap(arena, client_.context(), entity));
        return single(Traits::createName(), true, [&]() {
            return Traits::create(client_.proxy(), &request, response);
        }, response);
    }

    Dto update(Id id, const Dto& changes) {
        Arena arena;
        typename Traits::UpdateRequest request;
        typename Traits::UpdateResponse response;
        request.id = static_cast<LONG64>(id);
        Traits::setRecord(request, toSoap(arena, client_.context(), changes));
        return single(Traits::updateName(), true, [&]() {
            return Traits::update(client_.proxy(), &request, response);
        }, response);
    }

    Dto remove(Id id) {
        typename Traits::DeleteRequest request;
        typename Traits::DeleteResponse response;
        request.id = static_cast<LONG64>(id);
        return single(Traits::deleteName(), true, [&]() {
            return Traits::remove(client_.proxy(), &request, response);
        }, response);
    }

private:
    template <class Call, class Response>
    Dto single(const char* operation, bool isWrite, Call call, Response& response) {
        Dto result;
        client_.invoke(operation, isWrite, call, [&]() {
            const Wire* wire = Traits::record(response);
            if (wire == NULL) {
                throw ProtocolError(std::string(operation) + ": the answer carries no record");
            }
            result = toDto(client_.context(), *wire);
        });
        return result;
    }

    SoapClient& client_;
};

class SoapBankGateway : public BankGateway {
public:
    explicit SoapBankGateway(const SoapGatewayOptions& options)
        : client_(options),
          customers_(client_),
          accounts_(client_),
          cards_(client_),
          transactions_(client_),
          transfers_(client_),
          fxRates_(client_) {}

    EntityGateway<Customer>& customers() { return customers_; }
    EntityGateway<Account>& accounts() { return accounts_; }
    EntityGateway<Card>& cards() { return cards_; }
    EntityGateway<Transaction>& transactions() { return transactions_; }
    EntityGateway<Transfer>& transfers() { return transfers_; }
    EntityGateway<FxRate>& fxRates() { return fxRates_; }

    SessionInfo session() const { return client_.session(); }
    void resetSession() { client_.resetSession(); }

private:
    SoapClient client_;
    SoapEntityGateway<CustomerTraits> customers_;
    SoapEntityGateway<AccountTraits> accounts_;
    SoapEntityGateway<CardTraits> cards_;
    SoapEntityGateway<TransactionTraits> transactions_;
    SoapEntityGateway<TransferTraits> transfers_;
    SoapEntityGateway<FxRateTraits> fxRates_;
};

} // namespace

std::unique_ptr<BankGateway> makeSoapGateway(const SoapGatewayOptions& options) {
    return std::unique_ptr<BankGateway>(new SoapBankGateway(options));
}

} // namespace soap
} // namespace bank
