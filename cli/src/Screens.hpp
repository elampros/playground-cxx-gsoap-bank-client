// Screens.hpp - small helpers shared by the *Screens.cpp files. Internal.
#ifndef BANK_CLI_SCREENS_HPP
#define BANK_CLI_SCREENS_HPP

#include <sstream>
#include <string>

#include "bank/cli/Console.hpp"
#include "bank/cli/Menu.hpp"
#include "bank/cli/Table.hpp"
#include "bank/cli/Views.hpp"

namespace bank {
namespace cli {

template <class T>
void showRecord(Console& console, const T& record, const std::string& title) {
    console.heading(title);
    printDetails(console.out(), View<T>::details(record));
}

inline std::string idText(Id id) {
    std::ostringstream out;
    out << id;
    return out.str();
}

/// A record screen's loop step: what the user typed, or "" to leave.
inline std::string askAction(Console& console, const std::string& actions) {
    console.dim(actions + " \xC2\xB7 Enter back");
    return console.readLine("> ");
}

} // namespace cli
} // namespace bank

#endif
