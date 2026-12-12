#include <catch2/catch_test_macros.hpp>
#include "timer.h"

// The server advances the shared clock explicitly. Leave it fixed in these tests.
TEST_CASE("A disabled timer never fires", "[timer]") {
	Timer timer;
	CHECK_FALSE(timer.Enabled());
	CHECK_FALSE(timer.Check());
	timer.Start(25);
	timer.Disable();
	CHECK_FALSE(timer.Enabled());
	CHECK_FALSE(timer.Check());
}

TEST_CASE("Starting a timer enables the requested interval", "[timer]") {
	Timer timer;
	timer.Start(25);
	CHECK(timer.Enabled());
	CHECK(timer.GetRemainingTime() == 25);
	CHECK_FALSE(timer.Check());
}

TEST_CASE("Trigger enables the timer until a resetting check", "[timer]") {
	Timer timer(25);
	timer.Disable();
	timer.Trigger();
	CHECK(timer.Enabled());
	CHECK(timer.GetRemainingTime() == 0);
	CHECK(timer.Check(false));
	CHECK(timer.Check());
	CHECK_FALSE(timer.Check());
	CHECK(timer.GetRemainingTime() == 25);
}
