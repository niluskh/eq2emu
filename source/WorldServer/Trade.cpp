#include "Trade.h"
#include "Items/Items.h"
#include "Entity.h"
#include "Bots/Bot.h"
#include "../common/Log.h"
#include "Rules/Rules.h"

extern ConfigReader configReader;
extern RuleManager rule_manager;

Trade::Trade(Entity* trader1, Entity* trader2) {
	this->trader1 = trader1;
	this->trader2 = trader2;

	trade_max_slots = 12;
	
	if(trader1->IsPlayer()) {
		if(static_cast<Player*>(trader1)->GetClient() && static_cast<Player*>(trader1)->GetClient()->GetVersion() <= 561) {
			trade_max_slots = 6;
		}
	}
	
	if(trader2->IsPlayer()) {
		if(static_cast<Player*>(trader2)->GetClient() && static_cast<Player*>(trader2)->GetClient()->GetVersion() <= 561) {
			trade_max_slots = 6;
		}
	}
	trader1_accepted = false;
	trader2_accepted = false;

	convert_coins = rule_manager.GetZoneRule(trader1->GetZoneID(), R_Player, AutoConvertCoins)->GetBool();


	OpenTradeWindow();
}

Trade::~Trade() {

}

int8 Trade::AddItemToTrade(Entity* character, Item* item, int8 quantity, int8 slot) {
	LogWrite(PLAYER__ERROR, 0, "Trade", "Player (%s) adding item (%u) to slot %u of the trade window", character->GetName(), item->details.item_id, slot);
	if (slot == 255)
		slot = GetNextFreeSlot(character);
	if(!quantity)
		quantity = 1;
	
	if (slot < 0) {
		LogWrite(PLAYER__ERROR, 0, "Trade", "Player (%s) tried to add an item to an invalid trade slot (%u)", character->GetName(), slot);
		return 255;
	}
	else if(slot >= trade_max_slots) {
		return 254;
	}
	else if(quantity > item->details.count) {
		return 253;
	}

	Entity* other = GetTradee(character);
	const int8 result = CheckItem(character, item, other);

	if (result == 0) {
		if (character == trader1) {
			Trader1ItemAdd(item, quantity, slot);
			// Only trader2 can be a bot so only
			// need to do the bot check here
			if (trader2->IsBot()) {
				static_cast<Bot*>(trader2)->TradeItemAdded(item);
			}
		}
		else if (character == trader2)
			Trader2ItemAdd(item, quantity, slot);
		else {
			LogWrite(PLAYER__ERROR, 0, "Trade", "Player (%s) tried to add an item to a trade but was neither trader1 or trader2", character->GetName());
			return 255;
		}
	}

	SendTradePacket();
	return result;
}

int8 Trade::CheckItem(Entity* trader, Item* item, Entity* other) {
	int8 ret = 0;
	map<int8, TradeItemInfo>* list = nullptr;
	map<int8, TradeItemInfo>::iterator itr;

	bool other_is_bot = false;
	
	if(other)
		other_is_bot = other->IsBot();
	
	if (trader == trader1)
		list = &trader1_items;
	else if (trader == trader2)
		list = &trader2_items;

	if (list) {
		if (trader->IsPlayer()) {
			// Check to see if the item is already in the trade
			for (itr = list->begin(); itr != list->end(); itr++) {
				if (itr->second.item->details.unique_id == item->details.unique_id) {
					ret = 1;
					break;
				}
			}

			// Only allow heirloom and no-trade items to be traded with a bot
			if (!other_is_bot) {
				if (item->CheckFlag(NO_TRADE))
					ret = 2;
				if (item->CheckFlag2(HEIRLOOM)) {
					if(other->IsPlayer() && item->grouped_char_ids.find(static_cast<Player*>(other)->GetCharacterID()) != item->grouped_char_ids.end()) {
					double diffInSeconds = 0.0; std::difftime(std::time(nullptr), item->created);
						if(item->CheckFlag(ATTUNED) || ((diffInSeconds = std::difftime(std::time(nullptr), item->created)) && diffInSeconds >= rule_manager.GetGlobalRule(R_Player, HeirloomItemShareExpiration)->GetFloat())) {
							ret = 3; // denied heirloom cannot be transferred to outside of group after 48 hours (by rule setting) or if already attuned
						}
					}
					else {
						ret = 3; // not part of the group/raid
					}
				}
			}
		}
	}

	return ret;
}

void Trade::RemoveItemFromTrade(Entity* character, int8 slot) {
	map<int8, TradeItemInfo>* list = nullptr;

	if (character == trader1)
		list = &trader1_items;
	else if (character == trader2)
		list = &trader2_items;

	if (list) {
		if (list->count(slot) > 0) {
			list->erase(slot);
			SendTradePacket();
		}
		else
			LogWrite(PLAYER__ERROR, 0, "Trade", "Player (%s) tried to remove an item from a trade slot that was empty ", character->GetName());
	}
}

void Trade::ChangeOffer(Entity* character, unsigned denomination, int32 amount, bool add) {
	if (!character->IsPlayer() || !GetTradee(character) || denomination >= 4 ||
	    !amount || trader1_accepted || trader2_accepted) return;
	auto& offer = character == trader1 ? trader1_coins : trader2_coins;
	const auto held = character->GetInfoStruct()->purse();
	if (convert_coins) {
		const auto value = amount * CoinPurse::units[denomination];
		if (add) {
			if (offer.value()+value > held.value() || !offer.credit(value, true)) return;
		} else if (!offer.debit(std::min(value, offer.value()), true)) return;
	} else {
		auto& coins = offer.count[denomination];
		if (add) {
			if (coins > held.count[denomination] || amount > held.count[denomination]-coins) {
				if (auto* client = static_cast<Player*>(character)->GetClient())
					client->SimpleMessage(CHANNEL_ERROR, "You do not have those coins.");
				return;
			}
			coins += amount;
		} else coins -= std::min(coins, amount);
	}
	SendTradePacket();
}

Entity* Trade::GetTradee(Entity* character) {
	if (character == trader1)
		return trader2;
	else if (character == trader2)
		return trader1;

	return nullptr;
}

bool Trade::SetTradeAccepted(Entity* character) {
	if (character == trader1)
		trader1_accepted = true;
	else if (character == trader2)
		trader2_accepted = true;
	else
		return false;

	Entity* other = GetTradee(character);
	if (other) {
		if (other->IsPlayer()) {
			Client* client = static_cast<Player*>(other)->GetClient();
			if(client) {
				PacketStruct* packet = configReader.getStruct("WS_PlayerTrade", client->GetVersion());
				if (packet) {
					packet->setDataByName("spawn_id", client->GetPlayer()->GetIDWithPlayerSpawn(character));
					packet->setDataByName("type", 16);
					client->QueuePacket(packet->serialize());
					safe_delete(packet);
				}
			}
		}
		else if (other->IsBot()) {
			Client* client = static_cast<Player*>(character)->GetClient();
			if (trader1_coins.value() > 0) {
				CancelTrade(other);
				if (client)
					client->SimpleMessage(CHANNEL_ERROR, "Bots can't take coins so the trade was canceled.");

				return true;
			}
			else {
				if (!static_cast<Bot*>(other)->CheckTradeItems(&trader1_items)) {
					CancelTrade(other);
					if (client)
						client->SimpleMessage(CHANNEL_ERROR, "There was an item the bot could not equip so the trade was canceled.");

					return true;
				}
				else
					trader2_accepted = true;
			}
		}

		if (HasAcceptedTrade(other)) {
			CompleteTrade();
			return true;
		}
	}

	return false;
}

bool Trade::HasAcceptedTrade(Entity* character) {
	if (character == trader1)
		return trader1_accepted;
	else if (character == trader2)
		return trader2_accepted;

	return false;
}

void Trade::CancelTrade(Entity* character) {
	Entity* other = GetTradee(character);
	if (other){
		if (other->IsPlayer()) {
			Client* client = static_cast<Player*>(other)->GetClient();
			if(client) {
				PacketStruct* packet = configReader.getStruct("WS_PlayerTrade", client->GetVersion());
				if (packet) {
					packet->setDataByName("spawn_id", client->GetPlayer()->GetIDWithPlayerSpawn(character));
					packet->setDataByName("type", 2);
					client->QueuePacket(packet->serialize());
					safe_delete(packet);
				}
			}
		}
		else if (other->IsBot())
			static_cast<Bot*>(other)->FinishTrade();
	}

	trader1->trade = nullptr;
	trader2->trade = nullptr;
}

void Trade::Trader1ItemAdd(Item* item, int8 quantity, int8 slot) {
	trader1_items[slot].item = item;
	trader1_items[slot].quantity = quantity;
}

void Trade::Trader2ItemAdd(Item* item, int8 quantity, int8 slot) {
	trader2_items[slot].item = item;
	trader2_items[slot].quantity = quantity;
}

Item* Trade::GetTraderSlot(Entity* trader, int8 slot) {
	if(trader == GetTrader1()) {
		map<int8, TradeItemInfo>::iterator itr = trader1_items.find(slot);
		if(itr != trader1_items.end()) {
			return itr->second.item;
		}
	}
	else if(trader == GetTrader2()) {
		map<int8, TradeItemInfo>::iterator itr = trader2_items.find(slot);
		if(itr != trader2_items.end()) {
			return itr->second.item;
		}
	}
	return nullptr;
}

void Trade::CompleteTrade() {
	if (trader1_coins.value() || trader2_coins.value()) {
		if (!trader1->IsPlayer() || !trader2->IsPlayer() ||
		    !trader1->GetInfoStruct()->tradeMoney(*trader2->GetInfoStruct(), trader1_coins, trader2_coins, convert_coins)) {
			CancelTrade(trader1);
			CancelTrade(trader2);
			return;
		}
		static_cast<Player*>(trader1)->MoneyChanged();
		static_cast<Player*>(trader2)->MoneyChanged();
	}
	map<int8, TradeItemInfo>::iterator itr;
	vector<Item*> trader1_item_pass;
	vector<Item*>::iterator itr2;
	string log_string = "TradeComplete:\n";

	if (trader1->IsPlayer()) {
		Player* player = static_cast<Player*>(trader1);
		Client* client = player->GetClient();
		if (client) {
			log_string += "Trader1 = ";
			log_string += trader1->GetName();
			log_string += "(" + to_string(client->GetCharacterID()) + ")\n";
			log_string += "Coins: " + to_string(trader1_coins.value()) + "\n";
			log_string += "Items:\n";
			for (itr = trader1_items.begin(); itr != trader1_items.end(); itr++) {
				// client->RemoveItem can delete the item so we need to store the item id's and quantity to give to trader2
				Item* newitem = new Item(itr->second.item);
				newitem->details.count = itr->second.quantity;
				trader1_item_pass.push_back(newitem);
				
				log_string += itr->second.item->name + " (" + to_string(itr->second.item->details.item_id) + ") x" + to_string(itr->second.quantity) + "\n";
				client->RemoveItem(itr->second.item, itr->second.quantity);
			}

			for (itr = trader2_items.begin(); itr != trader2_items.end(); itr++) {
				Item* newitem = new Item(itr->second.item);
				newitem->details.count = itr->second.quantity;
				client->AddItem(newitem, nullptr);
			}

			PacketStruct* packet = configReader.getStruct("WS_PlayerTrade", client->GetVersion());
			if (packet) {
				packet->setDataByName("spawn_id", client->GetPlayer()->GetIDWithPlayerSpawn(trader2));
				packet->setDataByName("type", 24);
				client->QueuePacket(packet->serialize());
				safe_delete(packet);
			}
		}
	}
	// trader1 is the player who starts the trade, will never be a bot, if trader1 is not a player something went horribly wrong.


	if (trader2->IsPlayer()) {
		Player* player = static_cast<Player*>(trader2);
		Client* client = player->GetClient();
		if (client) {
			log_string += "Trader2 = ";
			log_string += trader2->GetName();
			log_string += "(" + to_string(client->GetCharacterID()) + ")\n";
			log_string += "Coins: " + to_string(trader2_coins.value()) + "\n";
			log_string += "Items:\n";
			for (itr = trader2_items.begin(); itr != trader2_items.end(); itr++) {
				log_string += itr->second.item->name + " (" + to_string(itr->second.item->details.item_id) + ") x" + to_string(itr->second.quantity) + "\n";
				client->RemoveItem(itr->second.item, itr->second.quantity);
			}

			for (itr2 = trader1_item_pass.begin(); itr2 != trader1_item_pass.end(); itr2++) {
				client->AddItem(*itr2, nullptr);
			}

			PacketStruct* packet = configReader.getStruct("WS_PlayerTrade", client->GetVersion());
			if (packet) {
				packet->setDataByName("spawn_id", client->GetPlayer()->GetIDWithPlayerSpawn(trader1));
				packet->setDataByName("type", 24);
				client->QueuePacket(packet->serialize());
				safe_delete(packet);
			}
		}
	}
	else if (trader2->IsBot()) {
		Bot* bot = static_cast<Bot*>(trader2);
		log_string += "Trader2 is a bot";
		for (itr = trader2_items.begin(); itr != trader2_items.end(); itr++) {
			bot->RemoveItem(itr->second.item);
		}

		for (itr2 = trader1_item_pass.begin(); itr2 != trader1_item_pass.end(); itr2++) {
			bot->GiveItem(*itr2);
		}	
		bot->FinishTrade();
	}

	LogWrite(PLAYER__INFO, 0, "Trade", log_string.c_str());

	trader1->trade = nullptr;
	trader2->trade = nullptr;
}

void Trade::OpenTradeWindow() {
	if (trader1->IsPlayer()) {
		Client* client = static_cast<Player*>(trader1)->GetClient();
		if(client) {
			PacketStruct* packet = configReader.getStruct("WS_PlayerTrade", client->GetVersion());
			if (packet) {
				packet->setDataByName("spawn_id", client->GetPlayer()->GetIDWithPlayerSpawn(trader2));
				packet->setDataByName("type", 1);
				client->QueuePacket(packet->serialize());
				safe_delete(packet);
			}
		}
	}

	if (trader2->IsPlayer()) {
		Client* client = static_cast<Player*>(trader2)->GetClient();
		if(client) {
			PacketStruct* packet = configReader.getStruct("WS_PlayerTrade", client->GetVersion());
			if (packet) {
				packet->setDataByName("spawn_id", client->GetPlayer()->GetIDWithPlayerSpawn(trader1));
				packet->setDataByName("type", 1);
				client->QueuePacket(packet->serialize());
				safe_delete(packet);
			}
		}
	}
}

void Trade::SendTradePacket() {
	if (trader1->IsPlayer()) {
		Client* client = static_cast<Player*>(trader1)->GetClient();
		if(!client) {
			return;
		}
		
		PacketStruct* packet = configReader.getStruct("WS_PlayerTrade", client->GetVersion());
		if (packet) {
			packet->setDataByName("spawn_id", client->GetPlayer()->GetIDWithPlayerSpawn(trader2));
			packet->setDataByName("type", 1);

			int8 size = static_cast<int8>(trader1_items.size());
			int8 i = 0;
			map<int8, TradeItemInfo>::iterator itr;

			packet->setArrayLengthByName("your_item_count", size);
			for (itr = trader1_items.begin(); itr != trader1_items.end(); itr++) {
				packet->setArrayDataByName("your_item_unknown1", 1, i);
				packet->setArrayDataByName("your_item_unknown2", 1, i);
				packet->setArrayDataByName("your_item_slot", itr->first, i);
				packet->setArrayDataByName("your_item_id", itr->second.item->details.item_id, i);
				packet->setArrayDataByName("your_item_name", itr->second.item->name.c_str(), i);
				packet->setArrayDataByName("your_item_quantity", itr->second.quantity, i);
				packet->setArrayDataByName("your_item_icon", itr->second.item->GetIcon(client->GetVersion()), i);
				packet->setArrayDataByName("your_item_background", 0, i); // No clue on this value yet
				i++;
			}
			int32 plat = 0;
			int32 gold = 0;
			int32 silver = 0;
			int32 copper = 0;

			CalculateCoins(trader1_coins, plat, gold, silver, copper);
			packet->setDataByName("your_copper", copper);
			packet->setDataByName("your_silver", silver);
			packet->setDataByName("your_gold", gold);
			packet->setDataByName("your_plat", plat);
			

			size = static_cast<int8>(trader2_items.size());
			i = 0;

			packet->setArrayLengthByName("their_item_count", size);
			for (itr = trader2_items.begin(); itr != trader2_items.end(); itr++) {
				packet->setArrayDataByName("their_item_unknown1", 1, i);
				packet->setArrayDataByName("their_item_unknown2", 1, i);
				packet->setArrayDataByName("their_item_slot", itr->first, i);
				packet->setArrayDataByName("their_item_id", itr->second.item->details.item_id, i);
				packet->setArrayDataByName("their_item_name", itr->second.item->name.c_str(), i);
				packet->setArrayDataByName("their_item_quantity", itr->second.quantity, i);
				packet->setArrayDataByName("their_item_icon", itr->second.item->GetIcon(client->GetVersion()), i);
				packet->setArrayDataByName("their_item_background", 0, i); // No clue on this value yet
				i++;
			}

			plat = 0;
			gold = 0;
			silver = 0;
			copper = 0;

			CalculateCoins(trader2_coins, plat, gold, silver, copper);
			packet->setDataByName("their_copper", copper);
			packet->setDataByName("their_silver", silver);
			packet->setDataByName("their_gold", gold);
			packet->setDataByName("their_plat", plat);

			client->QueuePacket(packet->serialize());
			safe_delete(packet);
		}
	}

	if (trader2->IsPlayer()) {
		Client* client = static_cast<Player*>(trader2)->GetClient();
		if(!client) {
			return;
		}
		PacketStruct* packet2 = configReader.getStruct("WS_PlayerTrade", client->GetVersion());
		if (packet2) {
			packet2->setDataByName("spawn_id", client->GetPlayer()->GetIDWithPlayerSpawn(trader1));
			packet2->setDataByName("type", 1);

			int8 size = static_cast<int8>(trader2_items.size());
			int8 i = 0;
			map<int8, TradeItemInfo>::iterator itr;

			packet2->setArrayLengthByName("your_item_count", size);
			for (itr = trader2_items.begin(); itr != trader2_items.end(); itr++) {
				packet2->setArrayDataByName("your_item_unknown1", 1, i);
				packet2->setArrayDataByName("your_item_unknown2", 1, i);
				packet2->setArrayDataByName("your_item_slot", itr->first, i);
				packet2->setArrayDataByName("your_item_id", itr->second.item->details.item_id, i);
				packet2->setArrayDataByName("your_item_name", itr->second.item->name.c_str(), i);
				packet2->setArrayDataByName("your_item_quantity", itr->second.quantity, i);
				packet2->setArrayDataByName("your_item_icon", itr->second.item->GetIcon(client->GetVersion()), i);
				packet2->setArrayDataByName("your_item_background", 0, i); // No clue on this value yet
				i++;
			}
			int32 plat = 0;
			int32 gold = 0;
			int32 silver = 0;
			int32 copper = 0;

			CalculateCoins(trader2_coins, plat, gold, silver, copper);
			packet2->setDataByName("your_copper", copper);
			packet2->setDataByName("your_silver", silver);
			packet2->setDataByName("your_gold", gold);
			packet2->setDataByName("your_plat", plat);

			size = static_cast<int8>(trader1_items.size());
			i = 0;

			packet2->setArrayLengthByName("their_item_count", size);
			for (itr = trader1_items.begin(); itr != trader1_items.end(); itr++) {
				packet2->setArrayDataByName("their_item_unknown1", 1, i);
				packet2->setArrayDataByName("their_item_unknown2", 1, i);
				packet2->setArrayDataByName("their_item_slot", itr->first, i);
				packet2->setArrayDataByName("their_item_id", itr->second.item->details.item_id, i);
				packet2->setArrayDataByName("their_item_name", itr->second.item->name.c_str(), i);
				packet2->setArrayDataByName("their_item_quantity", itr->second.quantity, i);
				packet2->setArrayDataByName("their_item_icon", itr->second.item->GetIcon(client->GetVersion()), i);
				packet2->setArrayDataByName("their_item_background", 0, i); // No clue on this value yet
				i++;
			}

			plat = 0;
			gold = 0;
			silver = 0;
			copper = 0;

			CalculateCoins(trader1_coins, plat, gold, silver, copper);
			packet2->setDataByName("their_copper", copper);
			packet2->setDataByName("their_silver", silver);
			packet2->setDataByName("their_gold", gold);
			packet2->setDataByName("their_plat", plat);
			
			client->QueuePacket(packet2->serialize());
			safe_delete(packet2);
		}
	}
}

void Trade::CalculateCoins(const CoinPurse& val, int32& plat, int32& gold, int32& silver, int32& copper) {
	copper = val.count[0];
	silver = val.count[1];
	gold = val.count[2];
	plat = val.count[3];
}

int8 Trade::GetNextFreeSlot(Entity* character) {
	map<int8, TradeItemInfo>* list = nullptr;

	if (character == trader1)
		list = &trader1_items;
	else if (character == trader2)
		list = &trader2_items;
	else
		return 255;

	int8 ret = 255;
	for (int8 index = 0; index < 12; index++) {
		if (list->count(index) == 0) {
			ret = index;
			break;
		}
	}

	return ret;
}