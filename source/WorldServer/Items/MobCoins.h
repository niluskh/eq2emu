#pragma once

#include <cstdint>
#include <limits>
#include <string_view>

namespace mob_coins {

// Fixed-point rates keep decimal half-copper ties exact.
constexpr std::uint32_t Unit = 10000;
constexpr std::uint32_t MaxRate = 100 * Unit;

constexpr std::uint32_t ParseRate(std::string_view text) {
	std::uint32_t value = 0;
	std::uint32_t scale = Unit;
	bool fractional = false;
	if (text.empty() || text.front() == '.' || text.back() == '.')
		return Unit;

	for (char digit : text) {
		if (digit == '.' && !fractional) {
			fractional = true;
			continue;
		}
		if (digit < '0' || digit > '9')
			return Unit;
		if (fractional) {
			scale /= 10;
			if (!scale)
				return Unit;
		}
		value = value * 10 + (digit - '0');
		if (value > MaxRate)
			return Unit;
	}
	return value <= MaxRate / scale ? value * scale : Unit;
}

constexpr std::uint32_t Accumulate(std::uint32_t balance, std::uint32_t rolled, std::uint32_t rate) {
	constexpr auto limit = (std::numeric_limits<std::uint32_t>::max)();
	const std::uint64_t product = static_cast<std::uint64_t>(rolled) * rate;
	const auto copper = (product + Unit / 2) / Unit;
	return copper > limit - balance ? limit : balance + static_cast<std::uint32_t>(copper);
}

} // namespace mob_coins
