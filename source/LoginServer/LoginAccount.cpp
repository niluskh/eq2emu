/*  
	EQ2Emulator:  Everquest II Server Emulator
	Copyright (C) 2007  EQ2EMulator Development Team (http://www.eq2emulator.net)

	This file is part of EQ2Emulator.
*/
#include "LoginAccount.h"

LoginAccount::LoginAccount() = default;
LoginAccount::~LoginAccount(){
	for(auto& profile : charlist){
		safe_delete(profile);
	}
}

void LoginAccount::flushCharacters ( )
{
	for(auto& profile : charlist){
		safe_delete(profile);
	}

	charlist.clear ( );
}

CharSelectProfile* LoginAccount::getCharacter(char* name){
	EQ2_16BitString temp;
	for(auto* profile : charlist){
		temp = profile->packet->getType_EQ2_16BitString_ByName("name");
		if(strcmp(temp.data.c_str(), name)==0)
			return profile;
	}
	return nullptr;
}
void LoginAccount::removeCharacter(const char* name, int16 version){
	vector<CharSelectProfile*>::iterator iter;
	CharSelectProfile* profile = nullptr;
	EQ2_16BitString temp;
	for(iter = charlist.begin(); iter != charlist.end(); iter++){
		profile = *iter;
		temp = profile->packet->getType_EQ2_16BitString_ByName("name");
		if(strcmp(temp.data.c_str(), name)==0){
			if(version <= 561) {
				profile->deleted = true; // workaround for char select crash on old clients
			}
			else {
				safe_delete(*iter);
				charlist.erase(iter);
			}
			return;
		}
	}
}