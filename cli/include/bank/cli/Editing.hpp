// bank/cli/Editing.hpp - asking for changes to an existing record.
//
// Every prompt shows the current value; Enter keeps it. Only what the user
// actually changes ends up in the changes record (absent fields are not
// sent), and the ChangeSet lists "before -> after" for the confirmation.
#ifndef BANK_CLI_EDITING_HPP
#define BANK_CLI_EDITING_HPP

#include <string>
#include <vector>

#include "bank/Dto.hpp"
#include "bank/cli/Console.hpp"
#include "bank/cli/Format.hpp"

namespace bank {
namespace cli {

class ChangeSet {
public:
    void note(const std::string& label, const std::string& before, const std::string& after) {
        lines_.push_back(DetailLine(label, before + "  \xE2\x86\x92  " + after));
    }
    bool empty() const { return lines_.empty(); }
    void print(Console& console) const;

private:
    std::vector<DetailLine> lines_;
};

void editText(Console& console, ChangeSet& changes, const std::string& label,
              const Nullable<std::string>& current, Nullable<std::string>& target);

void editChoice(Console& console, ChangeSet& changes, const std::string& label,
                const std::vector<std::string>& choices, const Nullable<std::string>& current,
                Nullable<std::string>& target);

void editAmount(Console& console, ChangeSet& changes, const std::string& label,
                const Nullable<double>& current, Nullable<double>& target);

void editWhole(Console& console, ChangeSet& changes, const std::string& label,
               const Nullable<std::int64_t>& current, Nullable<std::int64_t>& target);

void editFlag(Console& console, ChangeSet& changes, const std::string& label,
              const Nullable<bool>& current, Nullable<bool>& target);

/// Shows the changes and asks to apply them. False (with a note) when there
/// is nothing to apply or the user declines.
bool confirmChanges(Console& console, const ChangeSet& changes);

/// Deleting is not undone by Enter: the user types the record's id.
bool confirmDelete(Console& console, const std::string& what, Id id);

} // namespace cli
} // namespace bank

#endif
