// Settings.hpp - what bank-client reads from its JSON configuration file,
// described once with app-config-cxx. Every key is optional: with no file at
// all the client talks to the public test service with safe defaults.
//
//   bank-client --sample-config > bank-client.json
#ifndef BANK_APP_SETTINGS_HPP
#define BANK_APP_SETTINGS_HPP

#include <string>

#include "appconfig/appconfig.hpp"

namespace bank {
namespace app {

struct ServiceSettings {
    std::string endpoint;
    int connectTimeoutSeconds;
    int ioTimeoutSeconds;
    bool verifyTls;
    std::string caFile;
    std::string traceFile;

    ServiceSettings()
        : endpoint("https://api.sondahub.com/soap/bank"),
          connectTimeoutSeconds(10),
          ioTimeoutSeconds(30),
          verifyTls(true) {}

    void describe(appconfig::Binder& binder) {
        binder.optional("endpoint", endpoint, std::string("https://api.sondahub.com/soap/bank"))
            .notEmpty();
        binder.optional("connect_timeout_seconds", connectTimeoutSeconds, 10).inRange(1, 300);
        binder.optional("io_timeout_seconds", ioTimeoutSeconds, 30).inRange(1, 600);
        binder.optional("verify_tls", verifyTls, true);
        binder.optional("ca_file", caFile, std::string());
        binder.optional("trace_file", traceFile, std::string());
    }
};

struct UiSettings {
    int pageSize;
    bool colours;

    UiSettings() : pageSize(15), colours(true) {}

    void describe(appconfig::Binder& binder) {
        binder.optional("page_size", pageSize, 15).inRange(1, 100);
        binder.optional("colours", colours, true);
    }
};

struct AppSettings {
    ServiceSettings service;
    UiSettings ui;

    void describe(appconfig::Binder& binder) {
        binder.optionalSection("service", service);
        binder.optionalSection("ui", ui);
    }
};

} // namespace app
} // namespace bank

#endif
