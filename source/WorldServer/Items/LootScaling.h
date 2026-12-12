#pragma once

#include <charconv>
#include <cmath>
#include <optional>
#include <string_view>
#include <vector>

namespace loot {

inline double ParseMultiplier(std::string_view text) {
	if (text.empty())
		return 1;
	double value = 1;
	const char* end = text.data() + text.size();
	const auto parsed = std::from_chars(text.data(), end, value);
	if (parsed.ec != std::errc{} || parsed.ptr != end || !std::isfinite(value) || value < 0)
		return 1;
	return value > 100 ? 100 : value;
}

struct Multipliers {
	double chance = 1;
	double legendary = 1;
	double fabled = 1;

	bool Reweight() const { return legendary != 1 || fabled != 1; }
	bool Active() const { return chance != 1 || Reweight(); }

	bool Passes(float percent, float roll) const {
		if (!Active())
			return percent == 100 || percent >= roll;

		if (!std::isfinite(percent) || percent <= 0 || chance == 0)
			return false;
		const double scaled = percent * chance;
		return scaled >= 100 || scaled >= roll;
	}
};

enum class Tier { Other, Legendary, Fabled };

template<class Drop>
struct Selection {
	bool handled;
	Drop* winner;
};

// Use the caller's existing percent roll. An unaffected pool stays on the
// legacy path, including its rounding, ordering and treatment of exclusions.
template<class Drop, class Owned, class Classify>
Selection<Drop> Select(const std::vector<Drop*>& drops, const Multipliers& rates,
                      float roll, Owned owned, Classify classify) {
	if (!rates.Reweight())
		return {false, nullptr};

	struct Entry {
		Drop* drop;
		double cumulative;
	};
	std::vector<Entry> entries;
	double original = 0;
	double eligible = 0;
	double total = 0;
	bool changed = false;
	for (auto* drop : drops) {
		if (!std::isfinite(drop->probability) || drop->probability <= 0)
			continue;
		original += drop->probability;
		if (drop->no_drop_quest_completed_id || owned(drop->item_id))
			continue;

		const auto tier = classify(drop->item_id);
		if (!tier)
			continue;
		eligible += drop->probability;
		double factor = 1;
		if (*tier == Tier::Legendary)
			factor = rates.legendary;
		else if (*tier == Tier::Fabled)
			factor = rates.fabled;
		changed |= factor != 1;
		if (factor > 0) {
			total += factor * drop->probability;
			entries.push_back({drop, total});
		}
	}
	if (entries.empty())
		return {true, nullptr};
	if (!changed)
		return {false, nullptr};

	// The legacy denominator includes skipped rows and is capped at 100.
	// Repartition only the original winning interval, leaving its tail empty.
	const double denominator = original < 100 ? original : 100;
	const double winningPercent = eligible < denominator ? 100 * eligible / denominator : 100;
	if (winningPercent < 100 && roll >= winningPercent)
		return {true, nullptr};

	const double target = total * roll / winningPercent;
	for (const auto& entry : entries) {
		if (target < entry.cumulative)
			return {true, entry.drop};
	}
	// The production percent draw can land on the upper endpoint.
	return {true, entries.back().drop};
}

} // namespace loot
