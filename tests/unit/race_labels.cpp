#include <catch2/catch_test_macros.hpp>
#include <string_view>
#include <type_traits>
#include "RaceTypes/RaceTypes.h"

TEST_CASE("Race labels expose read-only values backed by the list", "[race]") {
	MasterRaceTypeList races;
	STATIC_REQUIRE(std::is_same_v<decltype(races.GetRaceTypeCategory(1)), const char*>);
	STATIC_REQUIRE(std::is_same_v<decltype(races.GetRaceTypeSubCategory(1)), const char*>);
	STATIC_REQUIRE(std::is_same_v<decltype(races.GetRaceTypeModelName(1)), const char*>);

	CHECK(std::string_view(races.GetRaceTypeCategory(1)).empty());
	CHECK(std::string_view(races.GetRaceTypeSubCategory(1)).empty());
	CHECK(std::string_view(races.GetRaceTypeModelName(1)).empty());

	char model[] = "Wolf";
	REQUIRE(races.AddRaceType(1, 2, "Animal", "Canine", model));
	model[0] = 'G';
	CHECK(std::string_view(races.GetRaceTypeCategory(1)) == "Animal");
	CHECK(std::string_view(races.GetRaceTypeSubCategory(1)) == "Canine");
	CHECK(std::string_view(races.GetRaceTypeModelName(1)) == "Wolf");

	REQUIRE(races.AddRaceType(1, 2, "Animal", "Feline", "Lynx", true));
	CHECK(std::string_view(races.GetRaceTypeModelName(1)) == "Lynx");
}
