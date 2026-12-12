#include <catch2/catch_test_macros.hpp>
#include <memory>
#include "ConfigReader.h"

// Stand in for the login entry point. Name lookup needs no database mappings.
ConfigReader configReader;
std::map<int16, OpcodeManager*> EQOpcodeManager;
std::map<int16, int16> EQOpcodeVersions;

TEST_CASE("Create character reply layout follows the login XML", "[packet]") {
	RegularOpcodeManager opcodes;
	EQOpcodeManager[0] = &opcodes;
	REQUIRE(configReader.LoadFile(LOGIN_STRUCTS));
	for (int16 version : {1, 1189}) {
		CAPTURE(version);
		std::unique_ptr<PacketStruct> packet(configReader.getStructByVersion("LS_CreateCharacterReply", version));
		REQUIRE(packet);
		packet->setDataByName("account_id", int32(0x12345678));
		if (version == 1189)
			packet->setDataByName("unknown", int32(0xffffffff));
		packet->setDataByName("response", int8(1));
		packet->setMediumStringByName("name", "Ada");

		// LoginStructs.xml adds four bytes after the account ID in 1189.
		// The response precedes a little-endian 16-bit length and three letters.
		const std::vector<unsigned char> early{0x78,0x56,0x34,0x12,1,3,0,'A','d','a'};
		const std::vector<unsigned char> later{0x78,0x56,0x34,0x12,0xff,0xff,0xff,0xff,1,3,0,'A','d','a'};
		const auto& bytes = *packet->serializeString();
		CHECK(std::vector<unsigned char>(bytes.begin(), bytes.end()) == (version == 1 ? early : later));
	}
	EQOpcodeManager.clear();
}
