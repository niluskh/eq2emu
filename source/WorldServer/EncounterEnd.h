#pragma once

namespace encounter {
template<class Actor>
bool activity(Actor& player) {
	return player.EngagedInCombat() || player.IsAggroed();
}

// A delayed kill (for example damage over time) must not stop a new target.
template<class Actor, class Victim>
void stopDeadTarget(Actor& player, Victim* dead) {
	if (!player.EngagedInCombat())
		return;
	auto* target = player.GetTarget();
	if (!target || target == dead || !target->Alive())
		player.StopCombat();
}

template<class Actor, class Victim>
void onDeath(Actor& player, Victim* dead) {
	player.RefreshRegen();
	stopDeadTarget(player, dead);
}
}
