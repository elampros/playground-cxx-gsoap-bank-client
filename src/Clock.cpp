#include "bank/Clock.hpp"

#include <cstdio>

namespace bank {

namespace {

bool realDay(int year, int month, int day) {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (year < 1900 || month < 1 || month > 12 || day < 1) { return false; }
    const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    const int last = days[month - 1] + (month == 2 && leap ? 1 : 0);
    return day <= last;
}

std::string format(std::time_t when, const char* pattern) {
    std::tm parts;
    gmtime_r(&when, &parts);
    char buffer[32];
    const std::size_t length = std::strftime(buffer, sizeof buffer, pattern, &parts);
    return std::string(buffer, length);
}

} // namespace

Clock systemClock() {
    return []() { return std::time(NULL); };
}

Timestamp toTimestamp(std::time_t when) { return format(when, "%Y-%m-%dT%H:%M:%SZ"); }

Date toDate(std::time_t when) { return format(when, "%Y-%m-%d"); }

bool isIsoDate(const std::string& text) {
    int year = 0, month = 0, day = 0;
    char tail = 0;
    if (text.size() != 10 || std::sscanf(text.c_str(), "%4d-%2d-%2d%c", &year, &month, &day, &tail) != 3) {
        return false;
    }
    return text[4] == '-' && text[7] == '-' && realDay(year, month, day);
}

bool parseTimestamp(const std::string& text, std::time_t& when) {
    int year = 0, month = 0, day = 0, hour = 0, minute = 0, second = 0;
    if (text.size() < 10 || !isIsoDate(text.substr(0, 10))) { return false; }
    std::sscanf(text.c_str(), "%4d-%2d-%2d", &year, &month, &day);

    std::string rest = text.substr(10);
    if (!rest.empty()) {
        if (rest[0] != 'T' && rest[0] != ' ') { return false; }
        rest = rest.substr(1);
        if (!rest.empty() && rest[rest.size() - 1] == 'Z') { rest.erase(rest.size() - 1); }
        char tail = 0;
        int fields = std::sscanf(rest.c_str(), "%2d:%2d:%2d%c", &hour, &minute, &second, &tail);
        if (fields == 2 && rest.size() == 5 && rest[2] == ':') {
            second = 0;
        } else if (!(fields == 3 && rest.size() == 8 && rest[2] == ':' && rest[5] == ':')) {
            return false;
        }
        if (hour > 23 || minute > 59 || second > 59) { return false; }
    }

    std::tm parts = std::tm();
    parts.tm_year = year - 1900;
    parts.tm_mon = month - 1;
    parts.tm_mday = day;
    parts.tm_hour = hour;
    parts.tm_min = minute;
    parts.tm_sec = second;
    when = timegm(&parts);
    return true;
}

} // namespace bank
