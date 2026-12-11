#pragma once

#include "../NPC_AI.h"
#include "Bot.h"

class BotBrain : public Brain {
public:
	BotBrain(Bot* body);
	~BotBrain() override;
	void Think() override;
	bool ProcessSpell(Entity* target, float distance) override;

	bool ProcessOutOfCombatSpells();

private:
	Bot* Body;

	bool ProcessCombat();
	void SetTarget();
};