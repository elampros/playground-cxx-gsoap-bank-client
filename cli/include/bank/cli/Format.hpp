// bank/cli/Format.hpp - turning values into text for tables and detail views.
#ifndef BANK_CLI_FORMAT_HPP
#define BANK_CLI_FORMAT_HPP

#include <string>
#include <vector>

#include "bank/Dto.hpp"

namespace bank {
namespace cli {

extern const char* const kAbsent;  // what an absent value shows as

std::string text(const Nullable<std::string>& value);
std::string number(const Nullable<Id>& value);
std::string money(const Nullable<double>& value, const Nullable<std::string>& currency = null);
std::string decimal(const Nullable<double>& value, int places);
std::string flag(const Nullable<bool>& value);
/// 2026-12-07T17:48:41Z -> 2026-12-07 17:48
std::string shortTime(const Nullable<Timestamp>& value);

/// Width on screen of UTF-8 text: one column per code point.
std::size_t displayWidth(const std::string& utf8);
/// Cut to `width` columns, marking the cut with "…".
std::string fitWidth(const std::string& utf8, std::size_t width);
std::string padRight(const std::string& utf8, std::size_t width);
std::string padLeft(const std::string& utf8, std::size_t width);

/// One "label: value" line of a detail view.
struct DetailLine {
    std::string label;
    std::string value;
    DetailLine(const std::string& l, const std::string& v) : label(l), value(v) {}
};

} // namespace cli
} // namespace bank

#endif
