// bank-client - a menu-driven command line client for the bank SOAP service.
//
// This file is the only place that knows every layer: it reads the settings,
// makes the SOAP gateway, puts the services on top of it and hands those to
// the menus. Nothing below it knows what is above.
#include <unistd.h>

#include <cstring>
#include <fstream>
#include <iostream>
#include <string>

#include "Settings.hpp"
#include "bank/Error.hpp"
#include "bank/cli/BankApp.hpp"
#include "bank/cli/Console.hpp"
#include "bank/services/BankServices.hpp"
#include "bank/soap/SoapGateway.hpp"

namespace {

const char* const kDefaultConfig = "bank-client.json";

void usage(std::ostream& out, const char* program) {
    out << "usage: " << program << " [options]\n"
        << "\n"
        << "  --config FILE     read settings from FILE (default: ./" << kDefaultConfig
        << " when it exists)\n"
        << "  --endpoint URL    talk to this service instead of the configured one\n"
        << "  --trace FILE      append every SOAP request and answer to FILE\n"
        << "  --no-colour       plain output\n"
        << "  --sample-config   print a settings file with every default, and exit\n"
        << "  --help            this text\n";
}

bool fileExists(const std::string& path) {
    std::ifstream file(path.c_str());
    return file.good();
}

} // namespace

int main(int argc, char** argv) {
    std::string configPath;
    std::string endpoint;
    std::string traceFile;
    bool noColour = false;

    for (int index = 1; index < argc; ++index) {
        const std::string arg = argv[index];
        const bool hasValue = index + 1 < argc;
        if (arg == "--help" || arg == "-h") {
            usage(std::cout, argv[0]);
            return 0;
        } else if (arg == "--sample-config") {
            std::cout << appconfig::sampleText<bank::app::AppSettings>() << "\n";
            return 0;
        } else if (arg == "--config" && hasValue) {
            configPath = argv[++index];
        } else if (arg == "--endpoint" && hasValue) {
            endpoint = argv[++index];
        } else if (arg == "--trace" && hasValue) {
            traceFile = argv[++index];
        } else if (arg == "--no-colour" || arg == "--no-color") {
            noColour = true;
        } else {
            std::cerr << "unknown or incomplete option: " << arg << "\n\n";
            usage(std::cerr, argv[0]);
            return 2;
        }
    }

    bank::app::AppSettings settings;
    try {
        if (!configPath.empty()) {
            appconfig::loadFromFileInto(settings, configPath);
        } else if (fileExists(kDefaultConfig)) {
            configPath = kDefaultConfig;
            appconfig::loadFromFileInto(settings, configPath);
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 2;
    }
    if (!endpoint.empty()) { settings.service.endpoint = endpoint; }
    if (!traceFile.empty()) { settings.service.traceFile = traceFile; }

    bank::soap::SoapGatewayOptions options;
    options.endpoint = settings.service.endpoint;
    options.connectTimeoutSeconds = settings.service.connectTimeoutSeconds;
    options.ioTimeoutSeconds = settings.service.ioTimeoutSeconds;
    options.verifyTls = settings.service.verifyTls;
    options.caFile = settings.service.caFile;
    options.traceFile = settings.service.traceFile;

    try {
        std::unique_ptr<bank::BankGateway> gateway = bank::soap::makeSoapGateway(options);
        bank::services::BankServices services(*gateway);

        const bool colours = settings.ui.colours && !noColour && isatty(STDOUT_FILENO) != 0;
        bank::cli::Console console(std::cin, std::cout, colours);

        bank::cli::UiOptions ui;
        ui.pageSize = settings.ui.pageSize;
        ui.endpointLabel = settings.service.endpoint;
        if (!settings.service.verifyTls) {
            console.warning("TLS certificate checks are off (verify_tls: false).");
        }

        bank::cli::BankApp(services, console, ui).run();
    } catch (const std::exception& error) {
        std::cerr << "bank-client: " << error.what() << "\n";
        return 1;
    }
    return 0;
}
