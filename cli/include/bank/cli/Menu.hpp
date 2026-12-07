// bank/cli/Menu.hpp - numbered menus with nesting.
//
//   Bank › Customers
//   ================
//     1. Browse customers
//     2. Find a customer by id
//     0. Back
//
// An action that throws a bank::Error does not end the program: the error is
// shown and the menu comes back. InputClosed passes through, to end the run.
#ifndef BANK_CLI_MENU_HPP
#define BANK_CLI_MENU_HPP

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "bank/cli/Console.hpp"

namespace bank {
namespace cli {

class Menu {
public:
    typedef std::function<void(Console&)> Action;
    typedef std::function<std::string()> StatusLine;

    explicit Menu(const std::string& title);

    /// An entry that runs `action`.
    Menu& add(const std::string& label, Action action);
    /// An entry that opens `submenu`.
    Menu& add(const std::string& label, const Menu& submenu);

    /// A line shown under the title each time the menu is drawn.
    Menu& status(StatusLine line);

    const std::string& title() const { return title_; }

    /// Runs until the user picks 0. `trail` is the path shown in the heading.
    void run(Console& console, const std::string& trail = std::string(),
             const std::string& leaveLabel = "Back") const;

private:
    struct Entry {
        std::string label;
        Action action;
        std::shared_ptr<Menu> submenu;
    };

    std::string title_;
    std::vector<Entry> entries_;
    StatusLine status_;
};

/// Shows any error the way the user should see it: what went wrong, the
/// fields at fault, and whether trying again might help.
void reportError(Console& console, const std::exception& error);

/// Runs `action`, reporting a bank::Error (and pausing) instead of throwing.
/// Returns false when it failed.
bool guarded(Console& console, const std::function<void()>& action);

} // namespace cli
} // namespace bank

#endif
