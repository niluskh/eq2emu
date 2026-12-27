#include <catch2/catch_test_macros.hpp>
#include "EncounterEnd.h"

namespace {
struct Opponent { bool Alive() const { return alive; } bool alive = true; };
struct Participant {
	Opponent* target;
	unsigned mode;
	unsigned remaining;
	bool engaged = true;
	bool EngagedInCombat() const { return mode != 0; }
	bool IsAggroed() const { return engaged; }
	void RefreshRegen() { engaged = remaining > 0; }
	Opponent* GetTarget() const { return target; }
	void StopCombat() { mode = 0; }
};
}

TEST_CASE("Every participant leaves combat on the last kill") {
	Opponent foe{false};
	for (unsigned mode : {1u, 2u}) {
		Participant killer{&foe, 0, 0}, helper{&foe, mode, 0};
		for (auto* p : {&killer, &helper}) {
			encounter::onDeath(*p, &foe);
			CHECK(p->mode == 0);
			CHECK_FALSE(encounter::activity(*p));
		}
	}
}

TEST_CASE("Stopping or losing the target keeps the remaining encounter active") {
	Opponent first{false}, second;
	Participant stopped{nullptr, 0, 1}, ranged{&first, 2, 1}, switched{&second, 1, 1};
	for (auto* p : {&stopped, &ranged, &switched}) {
		encounter::onDeath(*p, &first);
		CHECK(encounter::activity(*p));
		CHECK(p->mode == (p == &switched ? 1u : 0u));
	}
	second.alive = false;
	for (auto* p : {&stopped, &ranged, &switched}) {
		p->remaining = 0;
		encounter::onDeath(*p, &second);
		CHECK_FALSE(encounter::activity(*p));
	}
}
