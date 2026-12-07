#include "bank/cli/Menu.hpp"

#include <sstream>

#include "bank/Error.hpp"

namespace bank {
namespace cli {

Menu::Menu(const std::string& title) : title_(title) {}

Menu& Menu::add(const std::string& label, Action action) {
    Entry entry;
    entry.label = label;
    entry.action = action;
    entries_.push_back(entry);
    return *this;
}

Menu& Menu::add(const std::string& label, const Menu& submenu) {
    Entry entry;
    entry.label = label;
    entry.submenu = std::make_shared<Menu>(submenu);
    entries_.push_back(entry);
    return *this;
}

Menu& Menu::status(StatusLine line) {
    status_ = line;
    return *this;
}

void Menu::run(Console& console, const std::string& trail, const std::string& leaveLabel) const {
    const std::string here = trail.empty() ? title_ : trail + " \xE2\x80\xBA " + title_;
    for (;;) {
        console.heading(here);
        if (status_) { console.dim(status_()); }
        for (std::size_t index = 0; index < entries_.size(); ++index) {
            std::ostringstream line;
            line << "  " << (index + 1) << ". " << entries_[index].label;
            if (entries_[index].submenu) { line << " \xE2\x80\xA6"; }
            console.info(line.str());
        }
        console.info("  0. " + leaveLabel);

        const std::string answer = console.readLine("> ");
        if (answer.empty()) { continue; }
        if (answer == "0" || answer == "q") { return; }

        int choice = 0;
        if (!parseInt(answer, choice) || choice < 1 ||
            choice > static_cast<int>(entries_.size())) {
            console.warning("Pick a number from the menu.");
            continue;
        }

        const Entry& entry = entries_[static_cast<std::size_t>(choice - 1)];
        if (entry.submenu) {
            entry.submenu->run(console, here);
        } else {
            guarded(console, [&]() { entry.action(console); });
        }
    }
}

void reportError(Console& console, const std::exception& error) {
    const Error* bankError = dynamic_cast<const Error*>(&error);
    if (bankError == NULL) {
        console.error(std::string("Unexpected error: ") + error.what());
        return;
    }

    switch (bankError->category()) {
    case ErrorCategory::InvalidParams: console.error("Not accepted: " + std::string(error.what())); break;
    case ErrorCategory::NotFound:      console.error("Not found: " + std::string(error.what())); break;
    case ErrorCategory::Conflict:      console.error("Conflict: " + std::string(error.what())); break;
    case ErrorCategory::Precondition:  console.error("Refused: " + std::string(error.what())); break;
    case ErrorCategory::Unauthorized:  console.error("Not allowed: " + std::string(error.what())); break;
    case ErrorCategory::RateLimited:   console.error("Too many requests: " + std::string(error.what())); break;
    case ErrorCategory::Transport:
    case ErrorCategory::Timeout:       console.error("Cannot reach the bank: " + std::string(error.what())); break;
    case ErrorCategory::Protocol:      console.error("The bank answered something unreadable: " + std::string(error.what())); break;
    default:                           console.error(std::string(error.what())); break;
    }

    const ServiceError* serviceError = dynamic_cast<const ServiceError*>(&error);
    if (serviceError != NULL && serviceError->fieldErrors().size() > 1) {
        for (std::size_t index = 0; index < serviceError->fieldErrors().size(); ++index) {
            const FieldError& field = serviceError->fieldErrors()[index];
            console.error("  - " + field.field + ": " + field.message);
        }
    }
    if (bankError->isRetryable()) { console.dim("Trying again may help."); }
}

bool guarded(Console& console, const std::function<void()>& action) {
    try {
        action();
        return true;
    } catch (const InputClosed&) {
        throw;
    } catch (const std::exception& error) {
        reportError(console, error);
        console.pause();
        return false;
    }
}

} // namespace cli
} // namespace bank
