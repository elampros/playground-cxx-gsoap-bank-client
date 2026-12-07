#include "SoapClient.hpp"

#include <openssl/ssl.h>

#include <mutex>
#include <sstream>

#include "Namespaces.hpp"
#include "bank/Error.hpp"

namespace bank {
namespace soap {

namespace {

bool startsWith(const std::string& text, const std::string& prefix) {
    return text.compare(0, prefix.size(), prefix) == 0;
}

void initialiseTlsOnce() {
    static std::once_flag once;
    std::call_once(once, [] { soap_ssl_init(); });
}

std::string describe(struct ::soap* ctx) {
    std::string text;
    const char* fault = soap_fault_string(ctx);
    if (fault != NULL && *fault != '\0') { text = fault; }
    const char* detail = soap_fault_detail(ctx);
    if (detail != NULL && *detail != '\0') {
        if (!text.empty()) { text += ": "; }
        text += detail;
    }
    if (text.empty()) {
        std::ostringstream out;
        out << "gSOAP error " << ctx->error;
        text = out.str();
    }
    return text;
}

} // namespace

SoapClient::SoapClient(const SoapGatewayOptions& options)
    : endpoint_(options.endpoint),
      proxy_(SOAP_C_UTFSTRING | SOAP_IO_KEEPALIVE),
      writes_(0),
      originalSend_(NULL),
      originalReceive_(NULL) {
    if (endpoint_.empty()) { throw UsageError("the service endpoint is empty"); }
    if (!startsWith(endpoint_, "https://") && !startsWith(endpoint_, "http://")) {
        throw UsageError("the service endpoint must be an http:// or https:// URL: " + endpoint_);
    }

    proxy_.soap_endpoint = endpoint_.c_str();
    soap_set_namespaces(proxy_.soap, bankNamespaces());

    struct ::soap* ctx = context();
    ctx->connect_timeout = options.connectTimeoutSeconds;
    ctx->send_timeout = options.ioTimeoutSeconds;
    ctx->recv_timeout = options.ioTimeoutSeconds;
    ctx->user = this;

    if (startsWith(endpoint_, "https://")) { configureTls(options); }
    if (!options.traceFile.empty()) { configureTrace(options.traceFile); }
}

SoapClient::~SoapClient() {
    cleanup();
    proxy_.destroy();
}

void SoapClient::configureTls(const SoapGatewayOptions& options) {
    initialiseTlsOnce();
    struct ::soap* ctx = context();

    const unsigned short flags =
        options.verifyTls ? SOAP_SSL_DEFAULT : SOAP_SSL_NO_AUTHENTICATION;
    const char* caFile = options.caFile.empty() ? NULL : options.caFile.c_str();

    if (soap_ssl_client_context(ctx, flags, NULL, NULL, caFile, NULL, NULL) != SOAP_OK) {
        const std::string problem = describe(ctx);
        throw UsageError("cannot set up TLS: " + problem);
    }
    // No CA file given: trust what the system trusts.
    if (caFile == NULL && options.verifyTls && ctx->ctx != NULL) {
        SSL_CTX_set_default_verify_paths(ctx->ctx);
    }
}

void SoapClient::configureTrace(const std::string& traceFile) {
    trace_.open(traceFile.c_str(), std::ios::out | std::ios::app | std::ios::binary);
    if (!trace_) { throw UsageError("cannot open the trace file " + traceFile); }

    struct ::soap* ctx = context();
    originalSend_ = ctx->fsend;
    originalReceive_ = ctx->frecv;
    ctx->fsend = &SoapClient::traceSend;
    ctx->frecv = &SoapClient::traceReceive;
}

int SoapClient::traceSend(struct ::soap* ctx, const char* data, size_t length) {
    SoapClient* self = static_cast<SoapClient*>(ctx->user);
    self->trace_.write(data, static_cast<std::streamsize>(length));
    self->trace_.flush();
    return self->originalSend_(ctx, data, length);
}

size_t SoapClient::traceReceive(struct ::soap* ctx, char* data, size_t length) {
    SoapClient* self = static_cast<SoapClient*>(ctx->user);
    const size_t received = self->originalReceive_(ctx, data, length);
    self->trace_.write(data, static_cast<std::streamsize>(received));
    self->trace_.flush();
    return received;
}

void SoapClient::prepareHeader() {
    struct ::soap* ctx = context();
    ctx->header = NULL;
    if (!sessionToken_.empty()) {
        // gSOAP serialises from our string; it is not touched until the next call.
        proxy_.soap_header(&sessionToken_);
    }
}

void SoapClient::captureSession() {
    const SOAP_ENV__Header* header = context()->header;
    if (header != NULL && header->bank__Session != NULL && !header->bank__Session->empty()) {
        sessionToken_ = *header->bank__Session;
    }
}

void SoapClient::throwFailure(const char* operation) {
    struct ::soap* ctx = context();
    const int error = ctx->error;
    const std::string prefix = std::string(operation) + ": ";

    // 1. The service refused the request and told us why.
    if (ctx->fault != NULL) {
        const SOAP_ENV__Detail* detail =
            ctx->fault->detail != NULL ? ctx->fault->detail : ctx->fault->SOAP_ENV__Detail;
        if (detail != NULL && detail->bank__ServiceFault != NULL) {
            const _bank__ServiceFault& fault = *detail->bank__ServiceFault;
            std::vector<FieldError> fieldErrors;
            for (std::size_t index = 0; index < fault.error.size(); ++index) {
                if (fault.error[index] != NULL) {
                    fieldErrors.push_back(
                        FieldError(fault.error[index]->field, fault.error[index]->message));
                }
            }
            throwServiceError(fault.code, fault.message, fieldErrors);
        }
    }

    const std::string problem = describe(ctx);

    // 2. We could not talk to it.
    if (error == SOAP_EOF && ctx->errnum == 0) {
        throw TimeoutError(prefix + "timed out talking to " + endpoint_);
    }
    if (soap_tcp_error_check(error) || soap_ssl_error_check(error) ||
        soap_zlib_error_check(error)) {
        throw TransportError(prefix + "cannot reach " + endpoint_ + ": " + problem);
    }
    if (error == 429) {
        throw RateLimitedError("rate_limited", prefix + "the service is limiting requests (HTTP 429); "
                                                        "wait a little and try again");
    }
    if (error == 503) {
        throw ServerError("server", prefix + "the service is unavailable (HTTP 503)");
    }
    if (soap_http_error_check(error)) {
        std::ostringstream out;
        out << prefix << "HTTP error";
        if (error >= 100 && error < 600) { out << " " << error; }
        out << " from " << endpoint_ << ": " << problem;
        throw TransportError(out.str());
    }

    // 3. A SOAP fault without our detail: the service failed in a way it did
    //    not describe.
    if (soap_soap_error_check(error)) {
        throwServiceError("server", prefix + problem, std::vector<FieldError>());
    }

    // 4. An answer we could not read.
    throw ProtocolError(prefix + "unreadable answer: " + problem);
}

void SoapClient::cleanup() {
    proxy_.destroy();          // soap_destroy + soap_end: all gSOAP-managed memory
    context()->header = NULL;
    context()->fault = NULL;
}

SessionInfo SoapClient::session() const {
    SessionInfo info;
    info.active = !sessionToken_.empty();
    info.writes = writes_;
    return info;
}

void SoapClient::resetSession() {
    sessionToken_.clear();
    writes_ = 0;
}

} // namespace soap
} // namespace bank
