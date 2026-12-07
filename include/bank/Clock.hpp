// bank/Clock.hpp - the current time, and our ISO 8601 text forms of it.
//
// Services ask a Clock for "now" (defaults for booked_at, as_of, card
// expiry), so tests can fix the time.
#ifndef BANK_CLOCK_HPP
#define BANK_CLOCK_HPP

#include <ctime>
#include <functional>
#include <string>

#include "bank/Dto.hpp"

namespace bank {

typedef std::function<std::time_t()> Clock;

/// The machine's clock.
Clock systemClock();

/// 2026-12-07T09:30:00Z
Timestamp toTimestamp(std::time_t when);
/// 2026-12-07
Date toDate(std::time_t when);

/// Reads 2026-12-07T09:30:00Z, 2026-12-07T09:30Z, "2026-12-07 09:30" or
/// 2026-12-07 (midnight), all as UTC. False when it is none of these or not a
/// real date.
bool parseTimestamp(const std::string& text, std::time_t& when);

/// True for YYYY-MM-DD naming a real day.
bool isIsoDate(const std::string& text);

} // namespace bank

#endif
