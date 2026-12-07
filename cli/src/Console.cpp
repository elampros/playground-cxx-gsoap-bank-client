#include "bank/cli/Console.hpp"
#include "bank/cli/Format.hpp"

#include <cerrno>
#include <cstdlib>
#include <iostream>
#include <sstream>

namespace bank {
namespace cli {

namespace {

const char* const kBold = "1";
const char* const kGreen = "32";
const char* const kYellow = "33";
const char* const kRed = "31";
const char* const kDim = "2";
const char* const kCyan = "1;36";

} // namespace

std::string trim(const std::string& text) {
    const std::string::size_type first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) { return std::string(); }
    const std::string::size_type last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

bool parseId(const std::string& text, Id& value) {
    if (text.empty()) { return false; }
    errno = 0;
    char* end = NULL;
    const long long parsed = std::strtoll(text.c_str(), &end, 10);
    if (errno != 0 || end == text.c_str() || *end != '\0') { return false; }
    value = static_cast<Id>(parsed);
    return true;
}

bool parseInt(const std::string& text, int& value) {
    Id parsed = 0;
    if (!parseId(text, parsed) || parsed < -2147483647LL || parsed > 2147483647LL) {
        return false;
    }
    value = static_cast<int>(parsed);
    return true;
}

bool parseAmount(const std::string& text, double& value) {
    if (text.empty()) { return false; }
    std::string normalised = text;
    // Accept a decimal comma, as typed in Greece.
    if (normalised.find('.') == std::string::npos) {
        const std::string::size_type comma = normalised.find(',');
        if (comma != std::string::npos) { normalised[comma] = '.'; }
    }
    errno = 0;
    char* end = NULL;
    const double parsed = std::strtod(normalised.c_str(), &end);
    if (errno != 0 || end == normalised.c_str() || *end != '\0') { return false; }
    value = parsed;
    return true;
}

Console::Console(std::istream& in, std::ostream& out, bool colours)
    : in_(in), out_(out), colours_(colours) {}

std::string Console::paint(const char* code, const std::string& text) const {
    if (!colours_) { return text; }
    return std::string("\033[") + code + "m" + text + "\033[0m";
}

void Console::heading(const std::string& text) {
    const std::size_t width = displayWidth(text);
    out_ << "\n" << paint(kCyan, text) << "\n"
         << paint(kDim, std::string(width > 60 ? 60 : width, '=')) << "\n";
}

void Console::info(const std::string& text) { out_ << text << "\n"; }
void Console::success(const std::string& text) { out_ << paint(kGreen, text) << "\n"; }
void Console::warning(const std::string& text) { out_ << paint(kYellow, text) << "\n"; }
void Console::error(const std::string& text) { out_ << paint(kRed, text) << "\n"; }
void Console::dim(const std::string& text) { out_ << paint(kDim, text) << "\n"; }
void Console::blank() { out_ << "\n"; }

std::string Console::readLine(const std::string& prompt) {
    out_ << paint(kBold, prompt) << std::flush;
    std::string line;
    if (!std::getline(in_, line)) {
        out_ << "\n";
        throw InputClosed();
    }
    return trim(line);
}

void Console::pause() { readLine("(Enter to continue) "); }

std::string Console::askText(const std::string& label) {
    for (;;) {
        const std::string answer = readLine(label + ": ");
        if (!answer.empty()) { return answer; }
        warning("  required");
    }
}

Nullable<std::string> Console::askOptionalText(const std::string& label) {
    const std::string answer = readLine(label + " (optional): ");
    if (answer.empty()) { return null; }
    return answer;
}

Id Console::askId(const std::string& label) {
    for (;;) {
        Id value = 0;
        if (parseId(readLine(label + ": "), value) && value > 0) { return value; }
        warning("  a positive whole number, please");
    }
}

Nullable<Id> Console::askOptionalId(const std::string& label) {
    for (;;) {
        const std::string answer = readLine(label + " (optional): ");
        if (answer.empty()) { return null; }
        Id value = 0;
        if (parseId(answer, value) && value > 0) { return value; }
        warning("  a positive whole number, or Enter for none");
    }
}

double Console::askAmount(const std::string& label) {
    for (;;) {
        double value = 0;
        if (parseAmount(readLine(label + ": "), value)) { return value; }
        warning("  a number, e.g. 125.50");
    }
}

Nullable<double> Console::askOptionalAmount(const std::string& label) {
    for (;;) {
        const std::string answer = readLine(label + " (optional): ");
        if (answer.empty()) { return null; }
        double value = 0;
        if (parseAmount(answer, value)) { return value; }
        warning("  a number, e.g. 125.50, or Enter for none");
    }
}

std::string Console::askChoice(const std::string& label, const std::vector<std::string>& choices) {
    return *pickChoice(label, choices, false);
}

Nullable<std::string> Console::askOptionalChoice(const std::string& label,
                                                 const std::vector<std::string>& choices) {
    return pickChoice(label, choices, true);
}

Nullable<std::string> Console::pickChoice(const std::string& label,
                                          const std::vector<std::string>& choices,
                                          bool optional) {
    std::ostringstream listing;
    for (std::size_t index = 0; index < choices.size(); ++index) {
        listing << (index == 0 ? "  " : "  ") << (index + 1) << ") " << choices[index];
    }
    dim(listing.str());
    for (;;) {
        const std::string answer =
            readLine(label + (optional ? " (optional): " : ": "));
        if (answer.empty()) {
            if (optional) { return null; }
            warning("  required");
            continue;
        }
        int number = 0;
        if (parseInt(answer, number) && number >= 1 &&
            number <= static_cast<int>(choices.size())) {
            return choices[static_cast<std::size_t>(number - 1)];
        }
        for (std::size_t index = 0; index < choices.size(); ++index) {
            if (choices[index] == answer) { return answer; }
        }
        warning("  pick a number from the list");
    }
}

bool Console::confirm(const std::string& question) {
    for (;;) {
        const std::string answer = readLine(question + " [y/n]: ");
        if (answer == "y" || answer == "Y" || answer == "yes" || answer == "ν" || answer == "ναι") {
            return true;
        }
        if (answer == "n" || answer == "N" || answer == "no" || answer == "ο" || answer == "όχι") {
            return false;
        }
    }
}

} // namespace cli
} // namespace bank
