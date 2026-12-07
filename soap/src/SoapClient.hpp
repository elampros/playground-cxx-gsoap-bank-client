// SoapClient.hpp - one gSOAP context, the session token, and the rules for a
// call. Internal to bank_soap.
//
// Every operation goes through invoke(), which:
//   1. sends back the session token we hold (SOAP Header bank:Session)
//   2. makes the call
//   3. turns any failure into a bank::Error
//   4. keeps the newest session token from the answer's header
//   5. lets the caller copy the answer out, then frees all gSOAP memory
#ifndef BANK_SOAP_SOAP_CLIENT_HPP
#define BANK_SOAP_SOAP_CLIENT_HPP

#include <fstream>
#include <string>

#include "bank/BankGateway.hpp"
#include "bank/soap/SoapGateway.hpp"
#include "soapBankSoapProxy.h"

namespace bank {
namespace soap {

class SoapClient {
public:
    explicit SoapClient(const SoapGatewayOptions& options);
    ~SoapClient();

    BankSoapProxy& proxy() { return proxy_; }
    struct ::soap* context() { return proxy_.soap; }

    /// `call` returns the gSOAP status; `read` copies the answer out and runs
    /// only when the call succeeded. `operation` names the call in errors.
    template <class Call, class Read>
    void invoke(const char* operation, bool isWrite, Call call, Read read) {
        CleanupGuard guard(*this);
        prepareHeader();
        const int status = call();
        if (status != SOAP_OK) { throwFailure(operation); }
        captureSession();
        read();
        if (isWrite) { ++writes_; }
    }

    SessionInfo session() const;
    void resetSession();

private:
    struct CleanupGuard {
        explicit CleanupGuard(SoapClient& owner) : client(owner) {}
        ~CleanupGuard() { client.cleanup(); }
        SoapClient& client;
    };

    SoapClient(const SoapClient&);
    SoapClient& operator=(const SoapClient&);

    void configureTls(const SoapGatewayOptions& options);
    void configureTrace(const std::string& traceFile);
    void prepareHeader();
    void captureSession();
    [[noreturn]] void throwFailure(const char* operation);
    void cleanup();

    static int traceSend(struct ::soap* ctx, const char* data, size_t length);
    static size_t traceReceive(struct ::soap* ctx, char* data, size_t length);

    std::string endpoint_;
    BankSoapProxy proxy_;
    std::string sessionToken_;
    int writes_;

    std::ofstream trace_;
    int (*originalSend_)(struct ::soap*, const char*, size_t);
    size_t (*originalReceive_)(struct ::soap*, char*, size_t);
};

} // namespace soap
} // namespace bank

#endif // BANK_SOAP_SOAP_CLIENT_HPP
