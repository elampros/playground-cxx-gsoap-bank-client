// bank/cli/Console.hpp - line-based input and output for the menus.
//
// Works on any istream/ostream pair, so the screens can be driven by a script
// in tests. Colours are used only when told to (a terminal).
#ifndef BANK_CLI_CONSOLE_HPP
#define BANK_CLI_CONSOLE_HPP

#include <iosfwd>
#include <stdexcept>
#include <string>
#include <vector>

#include "bank/Dto.hpp"

namespace bank {
namespace cli {

/// The input ended (Ctrl-D, or the end of a script): leave quietly.
class InputClosed : public std::runtime_error {
public:
    InputClosed() : std::runtime_error("input closed") {}
};

class Console {
public:
    Console(std::istream& in, std::ostream& out, bool colours);

    std::ostream& out() { return out_; }

    // ---- output ----------------------------------------------------------
    void heading(const std::string& text);
    void info(const std::string& text);
    void success(const std::string& text);
    void warning(const std::string& text);
    void error(const std::string& text);
    void dim(const std::string& text);
    void blank();

    // ---- input -------------------------------------------------------------
    /// One line, trimmed. Throws InputClosed at the end of input.
    std::string readLine(const std::string& prompt);

    /// Waits for Enter.
    void pause();

    /// Asks until something is typed.
    std::string askText(const std::string& label);
    /// Empty answer: absent.
    Nullable<std::string> askOptionalText(const std::string& label);

    Id askId(const std::string& label);
    Nullable<Id> askOptionalId(const std::string& label);

    double askAmount(const std::string& label);
    Nullable<double> askOptionalAmount(const std::string& label);

    /// Offers numbered choices; accepts the number or the value itself.
    std::string askChoice(const std::string& label, const std::vector<std::string>& choices);
    /// As askChoice, but an empty answer means "none".
    Nullable<std::string> askOptionalChoice(const std::string& label,
                                            const std::vector<std::string>& choices);

    bool confirm(const std::string& question);

private:
    std::string paint(const char* code, const std::string& text) const;
    Nullable<std::string> pickChoice(const std::string& label,
                                     const std::vector<std::string>& choices, bool optional);

    std::istream& in_;
    std::ostream& out_;
    bool colours_;
};

/// Parses a whole string as a number; false when it is not one.
bool parseId(const std::string& text, Id& value);
bool parseInt(const std::string& text, int& value);
bool parseAmount(const std::string& text, double& value);

std::string trim(const std::string& text);

} // namespace cli
} // namespace bank

#endif // BANK_CLI_CONSOLE_HPP
