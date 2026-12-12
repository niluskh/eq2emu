#include <catch2/catch_test_macros.hpp>
#include "Items/LootScaling.h"

#include <random>

namespace {

struct Drop {
	int item_id;
	float probability;
	int no_drop_quest_completed_id = 0;
};

auto Draw(const std::vector<Drop*>& pool, loot::Multipliers rates, float roll, int owned = -1) {
	return loot::Select(pool, rates, roll, [owned](int id) { return id == owned; },
		[](int id) -> std::optional<loot::Tier> {
			switch (id) {
				case 0: return std::nullopt;
				case 7: return loot::Tier::Legendary;
				case 9: return loot::Tier::Fabled;
				default: return loot::Tier::Other;
			}
		});
}

} // namespace

TEST_CASE("Loot factors accept bounded nonnegative values and fail neutral") {
	for (auto bad : {"", "-1", "nan", "inf", "2x", "1e999"})
		CHECK(loot::ParseMultiplier(bad) == 1);
	CHECK(loot::ParseMultiplier("0") == 0);
	CHECK(loot::ParseMultiplier("0.5") == 0.5);
	CHECK(loot::ParseMultiplier("1000") == 100);
}

TEST_CASE("Neutral loot delegates to the original roll including exact endpoints") {
	loot::Multipliers rates;
	for (float chance : {0.f, 25.f, 100.f})
		for (float roll : {0.f, 25.f, 25.1f, 100.f, 100.01f})
			CHECK(rates.Passes(chance, roll) == (chance == 100 || chance >= roll));

	Drop legendary{7, 20};
	CHECK_FALSE(Draw({&legendary}, rates, 10).handled);
	rates.chance = 2;
	CHECK_FALSE(Draw({&legendary}, rates, 10).handled);
	CHECK_FALSE(rates.Passes(0, 0));
	CHECK(rates.Passes(25, 50));
	CHECK_FALSE(rates.Passes(25, 51));
	CHECK(rates.Passes(60, 100.01f));
	rates.chance = 0;
	CHECK_FALSE(rates.Passes(100, 0));
}

TEST_CASE("Adjusted selection normalizes positive eligible weights once per attempt") {
	for (float weight : {10.f, 25.f, 50.f}) {
		Drop other{2, weight}, legendary{7, weight}, fabled{9, weight}, mythical{12, weight};
		std::vector<Drop*> pool{&other, &legendary, &fabled, &mythical};
		const loot::Multipliers rates{1, 2, 1};
		CHECK(Draw(pool, rates, 19).winner == &other);
		CHECK(Draw(pool, rates, 20).winner == &legendary);
		CHECK(Draw(pool, rates, 60).winner == &fabled);
		CHECK(Draw(pool, rates, 80).winner == &mythical);
		CHECK(Draw(pool, rates, 100).winner == &mythical);
		CHECK(Draw(pool, {1, 1, 2}, 45).winner == &fabled);
		CHECK(legendary.probability == weight);
		CHECK(pool.front() == &other);
	}
}

TEST_CASE("Rarity factors never restore excluded entries or require a winner") {
	Drop quest{9, 100, 1}, owned{9, 100}, missing{0, 100}, zero{2, 0}, legendary{7, 1};
	const std::vector<Drop*> pool{&quest, &owned, &missing, &zero, &legendary};
	const loot::Multipliers rates{1, 2, 5};
	CHECK(Draw(pool, rates, 0, 9).winner == &legendary);
	CHECK_FALSE(Draw(pool, rates, 100, 9).winner);
	auto none = Draw(pool, {1, 0, 5}, 10, 9);
	CHECK(none.handled);
	CHECK_FALSE(none.winner);
	CHECK_FALSE(Draw({}, rates, 0).winner);
	CHECK_FALSE(Draw({&legendary}, {1, 1, 2}, 10).handled);
}

TEST_CASE("Seeded mixed rolls favor the independently boosted tier") {
	Drop common{2, 1}, legendary{7, 1}, fabled{9, 1};
	const std::vector<Drop*> pool{&common, &legendary, &fabled};
	std::mt19937 rng(72);
	int legends = 0, fables = 0;
	for (int i = 0; i < 10000; ++i) {
		const float roll = 100.f * std::generate_canonical<float, 24>(rng);
		legends += Draw(pool, {1, 2, 1}, roll).winner == &legendary;
		fables += Draw(pool, {1, 1, 2}, roll).winner == &fabled;
	}
	CHECK(legends > 4750);
	CHECK(legends < 5250);
	CHECK(fables > 4750);
	CHECK(fables < 5250);
}

TEST_CASE("Rarity changes preserve the excluded tail of a passing table") {
	for (float scale : {0.5f, 1.f, 2.f}) {
		Drop common{2, 60 * scale}, legendary{7, 20 * scale}, quest{9, 20 * scale, 1};
		const std::vector<Drop*> pool{&common, &legendary, &quest};
		int ordinary = 0, rare = 0, empty = 0;
		for (int i = 0; i < 100; ++i) {
			auto result = Draw(pool, {1, 2, 1}, i + 0.5f);
			REQUIRE(result.handled);
			ordinary += result.winner == &common;
			rare += result.winner == &legendary;
			empty += !result.winner;
		}
		// Totals above 100 use the capped denominator, as in the original loop.
		CHECK(ordinary == (scale > 1 ? 60 : 48));
		CHECK(rare == (scale > 1 ? 40 : 32));
		CHECK(empty == (scale > 1 ? 0 : 20));
		quest.no_drop_quest_completed_id = 0;
		if (scale <= 1)
			CHECK_FALSE(Draw(pool, {1, 2, 1}, 90, 9).winner);
		CHECK_FALSE(Draw(pool, {2, 1, 1}, 90, 9).handled);
	}
}
