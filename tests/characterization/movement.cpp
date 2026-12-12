#include <catch2/catch_test_macros.hpp>
#include "Zone/position.h"

// Zone/mob_movement_manager.cpp passes (X, Z, Y, heading) to the vec4
// overload of DistanceNoZ in Zone/position.cpp. Only X and Z contribute.
TEST_CASE("Horizontal movement distance uses the ground plane", "[movement]") {
	const glm::vec4 start(-1, -2, 10, 90);

	// A 3 by 4 right triangle across the origin has a hypotenuse of 5.
	CHECK(DistanceNoZ(start, glm::vec4(2, 2, 80, 180)) == 5.0f);
	CHECK(DistanceNoZ(start, start) == 0.0f);
	CHECK(DistanceNoZ(start, glm::vec4(-1, -2, -10, 270)) == 0.0f);
	// A single half-unit step preserves the fraction.
	CHECK(DistanceNoZ(start, glm::vec4(-1, -2.5f, 10, 90)) == 0.5f);
}
