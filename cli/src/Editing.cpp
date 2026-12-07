#include "bank/cli/Editing.hpp"

#include <sstream>

#include "bank/cli/Table.hpp"

namespace bank {
namespace cli {

namespace {

std::string prompt(const std::string& label, const std::string& current) {
    return label + " [" + current + "]: ";
}

} // namespace

void ChangeSet::print(Console& console) const { printDetails(console.out(), lines_); }

void editText(Console& console, ChangeSet& changes, const std::string& label,
              const Nullable<std::string>& current, Nullable<std::string>& target) {
    const std::string answer = console.readLine(prompt(label, text(current)));
    if (answer.empty() || (current && answer == *current)) { return; }
    target = answer;
    changes.note(label, text(current), answer);
}

void editChoice(Console& console, ChangeSet& changes, const std::string& label,
                const std::vector<std::string>& choices, const Nullable<std::string>& current,
                Nullable<std::string>& target) {
    std::ostringstream listing;
    for (std::size_t index = 0; index < choices.size(); ++index) {
        listing << "  " << (index + 1) << ") " << choices[index];
    }
    console.dim(listing.str());
    for (;;) {
        const std::string answer = console.readLine(prompt(label, text(current)));
        if (answer.empty()) { return; }
        std::string picked;
        int number = 0;
        if (parseInt(answer, number) && number >= 1 && number <= static_cast<int>(choices.size())) {
            picked = choices[static_cast<std::size_t>(number - 1)];
        } else {
            for (std::size_t index = 0; index < choices.size(); ++index) {
                if (choices[index] == answer) { picked = answer; }
            }
        }
        if (picked.empty()) {
            console.warning("  pick a number from the list, or Enter to keep it");
            continue;
        }
        if (!(current && picked == *current)) {
            target = picked;
            changes.note(label, text(current), picked);
        }
        return;
    }
}

void editAmount(Console& console, ChangeSet& changes, const std::string& label,
                const Nullable<double>& current, Nullable<double>& target) {
    for (;;) {
        const std::string answer = console.readLine(prompt(label, decimal(current, 2)));
        if (answer.empty()) { return; }
        double value = 0;
        if (!parseAmount(answer, value)) {
            console.warning("  a number, e.g. 125.50, or Enter to keep it");
            continue;
        }
        if (!(current && *current == value)) {
            target = value;
            changes.note(label, decimal(current, 2), decimal(Nullable<double>(value), 2));
        }
        return;
    }
}

void editWhole(Console& console, ChangeSet& changes, const std::string& label,
               const Nullable<std::int64_t>& current, Nullable<std::int64_t>& target) {
    for (;;) {
        const std::string answer = console.readLine(prompt(label, number(current)));
        if (answer.empty()) { return; }
        Id value = 0;
        if (!parseId(answer, value)) {
            console.warning("  a whole number, or Enter to keep it");
            continue;
        }
        if (!(current && *current == value)) {
            target = value;
            changes.note(label, number(current), number(Nullable<Id>(value)));
        }
        return;
    }
}

void editFlag(Console& console, ChangeSet& changes, const std::string& label,
              const Nullable<bool>& current, Nullable<bool>& target) {
    for (;;) {
        const std::string answer = console.readLine(prompt(label + " (y/n)", flag(current)));
        if (answer.empty()) { return; }
        bool value = false;
        if (answer == "y" || answer == "yes" || answer == "ν") {
            value = true;
        } else if (answer == "n" || answer == "no" || answer == "ο") {
            value = false;
        } else {
            console.warning("  y or n, or Enter to keep it");
            continue;
        }
        if (!(current && *current == value)) {
            target = value;
            changes.note(label, flag(current), flag(Nullable<bool>(value)));
        }
        return;
    }
}

bool confirmChanges(Console& console, const ChangeSet& changes) {
    if (changes.empty()) {
        console.info("Nothing changed.");
        return false;
    }
    console.blank();
    changes.print(console);
    if (!console.confirm("Apply these changes?")) {
        console.warning("Nothing was changed.");
        return false;
    }
    return true;
}

bool confirmDelete(Console& console, const std::string& what, Id id) {
    std::ostringstream idText;
    idText << id;
    console.warning("Deleting " + what + " cannot be undone (except by starting the session over).");
    const std::string answer =
        console.readLine("Type " + idText.str() + " to delete it, or Enter to keep it: ");
    if (answer == idText.str()) { return true; }
    console.info("Kept.");
    return false;
}

} // namespace cli
} // namespace bank
