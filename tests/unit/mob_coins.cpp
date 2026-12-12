#include <catch2/catch_test_macros.hpp>
#include "Items/MobCoins.h"

#include <limits>

namespace {
using mob_coins::Accumulate;
using mob_coins::ParseRate;
constexpr auto Limit = (std::numeric_limits<std::uint32_t>::max)();
}

TEST_CASE("Mob coin rates use plain decimal factors and fail neutral", "[coins]") {
	CHECK(ParseRate("1.0") == mob_coins::Unit);
	CHECK(ParseRate("0") == 0);
	CHECK(ParseRate("0.0001") == 1);
	CHECK(ParseRate("100.0000") == mob_coins::MaxRate);
	for (auto bad : {"", "-1", "nan", "inf", "1e2", ".5", "2.", "2.0x",
	                 "2.0.0", "0.00001", "100.0001", "99999999999999999999"})
		CHECK(ParseRate(bad) == mob_coins::Unit);
}

TEST_CASE("Mob coin scaling applies only to the new award", "[coins]") {
	for (auto amount : {0u, 1u, 99u, 100u, 1000000u, Limit})
		CHECK(Accumulate(0, amount, ParseRate("1.0")) == amount);

	CHECK(Accumulate(31, 17, ParseRate("2.0")) == 65);
	CHECK(Accumulate(31, 17, ParseRate("0")) == 31);
	CHECK(Accumulate(31, 0, ParseRate("100")) == 31);
	CHECK(Accumulate(31, 17, ParseRate("bad")) == 48);

	const auto first = Accumulate(0, 9, ParseRate("2.0"));
	CHECK(Accumulate(first, 8, ParseRate("2.0")) == 34);
}

TEST_CASE("Mob coin amounts round half up in copper per roll", "[coins]") {
	CHECK(Accumulate(0, 1, ParseRate("0.4999")) == 0);
	CHECK(Accumulate(0, 1, ParseRate("0.5")) == 1);
	CHECK(Accumulate(0, 3, ParseRate("1.5")) == 5);
	CHECK(Accumulate(0, 100, ParseRate("1.005")) == 101);
	CHECK(Accumulate(0, 5000, ParseRate("0.0001")) == 1);
}

TEST_CASE("Mob coin multiplication and accumulation saturate before narrowing", "[coins]") {
	CHECK(Accumulate(0, Limit / 2, ParseRate("2")) == Limit - 1);
	CHECK(Accumulate(0, Limit / 2 + 1, ParseRate("2")) == Limit);
	CHECK(Accumulate(0, Limit, ParseRate("100")) == Limit);
	CHECK(Accumulate(Limit - 5, 2, ParseRate("2")) == Limit - 1);
	CHECK(Accumulate(Limit - 5, 3, ParseRate("2")) == Limit);
	CHECK(Accumulate(Limit, 1, ParseRate("1")) == Limit);
}
