#include "bank/cli/Format.hpp"

#include <iomanip>
#include <sstream>

namespace bank {
namespace cli {

const char* const kAbsent = "-";

std::string text(const Nullable<std::string>& value) {
    return value && !value->empty() ? *value : std::string(kAbsent);
}

std::string number(const Nullable<Id>& value) {
    if (!value) { return kAbsent; }
    std::ostringstream out;
    out << *value;
    return out.str();
}

std::string decimal(const Nullable<double>& value, int places) {
    if (!value) { return kAbsent; }
    std::ostringstream out;
    out << std::fixed << std::setprecision(places) << *value;
    return out.str();
}

std::string money(const Nullable<double>& value, const Nullable<std::string>& currency) {
    if (!value) { return kAbsent; }
    std::string out = decimal(value, 2);
    if (currency) { out += " " + *currency; }
    return out;
}

std::string flag(const Nullable<bool>& value) {
    if (!value) { return kAbsent; }
    return *value ? "yes" : "no";
}

std::string shortTime(const Nullable<Timestamp>& value) {
    if (!value) { return kAbsent; }
    const std::string& t = *value;
    if (t.size() >= 16 && t[10] == 'T') { return t.substr(0, 10) + " " + t.substr(11, 5); }
    return t;
}

std::size_t displayWidth(const std::string& utf8) {
    std::size_t width = 0;
    for (std::size_t index = 0; index < utf8.size(); ++index) {
        if ((static_cast<unsigned char>(utf8[index]) & 0xC0) != 0x80) { ++width; }
    }
    return width;
}

std::string fitWidth(const std::string& utf8, std::size_t width) {
    if (displayWidth(utf8) <= width) { return utf8; }
    if (width == 0) { return std::string(); }
    // Keep width-1 code points, then the ellipsis.
    std::size_t kept = 0;
    std::size_t index = 0;
    for (; index < utf8.size(); ++index) {
        if ((static_cast<unsigned char>(utf8[index]) & 0xC0) != 0x80) {
            if (kept == width - 1) { break; }
            ++kept;
        }
    }
    return utf8.substr(0, index) + "\xE2\x80\xA6";
}

std::string padRight(const std::string& utf8, std::size_t width) {
    const std::string fitted = fitWidth(utf8, width);
    return fitted + std::string(width - displayWidth(fitted), ' ');
}

std::string padLeft(const std::string& utf8, std::size_t width) {
    const std::string fitted = fitWidth(utf8, width);
    return std::string(width - displayWidth(fitted), ' ') + fitted;
}

} // namespace cli
} // namespace bank
