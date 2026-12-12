# Client versions from Login to World

[Lifecycle](ServerLifecycle.md) · [Account and character data](Persistence.md) · [Packet task #22](https://github.com/niluskh/eq2emu/issues/22)

For #31, compare **546** (the [January 2006 Desert of Flames example](../lua_functions/GetClientVersion.md#L9))
with **60085** (the [Altar of Malice era threshold in World](../../source/WorldServer/World.cpp#L3014-L3031)).
These are server-side examples at `1b1a078`. Neither identifies every build
of an expansion or establishes that a particular client can connect.

## Three separate decisions

1. **Opcode map.** [Login](../../source/LoginServer/net.cpp#L268-L281) and [World](../../source/WorldServer/net.cpp#L199-L212)
   each load database version ranges and opcode managers.
   [GetOpcodeVersion](../../source/common/MiscFunctions.cpp#L855-L869) returns the lower bound
   of the first matching inclusive range in map order, otherwise the input.
   The [Login handler](../../source/LoginServer/client.cpp#L163-L207) tries [LS_LoginRequest](../../server/LoginStructs.xml#L36-L65)
   at 1, retrying at 1208 for zero or an unmapped version. It requires a
   manager before setting the stream version and looking up the account.
   Actual range rows and numeric wire opcodes require matching data.
2. **Payload layout.** [ConfigReader::getStruct](../../source/common/ConfigReader.cpp#L69-L88)
   chooses the highest XML version at or below the requested version,
   subject to opcode checks. This lookup uses the client version, which
   can differ from the opcode range start. [Login's approval path](../../source/LoginServer/client.cpp#L457-L474)
   sets fields by name, [serializes](../../source/common/PacketStruct.cpp#L2239-L2248) and queues
   the reply. [EQStream](../../source/common/EQStream.cpp#L1000-L1010) supplies the client
   version for [EQ2Packet::PreparePacket](../../source/common/EQPacket.cpp#L65-L82) to translate
   the symbolic opcode via EmuToEQ.
3. **World session.** [Play selection](../../source/LoginServer/client.cpp#L324-L361) initiates a
   [UsertoWorld request](../../source/WorldServer/LoginServer.cpp#L369) and [Login handles the response](../../source/LoginServer/LWorld.cpp#L322-L360).
   World reads its own [LoginByNumRequest](../../server/WorldStructs.xml#L111-L135).
   [Its parser](../../source/WorldServer/client.cpp#L1135-L1180) also retries at 1208 when the first
   version is at least 1208. It rejects missing managers and passes account
   and access fields to HandleNewLogin. On the [successful zone path](../../source/WorldServer/client.cpp#L12252-L12279)
   it sets the stream version and spawn structures and transfers the client
   from the main list to the zone.

## Character creation reply

[LS_CreateCharacterReply](../../server/LoginStructs.xml#L5-L21) uses
OP_CreateCharacterReplyMsg. Offsets below count bytes from payload start.
All three definitions begin with four bytes of account_id at offset 0.

| Input | XML layout | unknown | response | name length | name bytes |
| --- | ---: | --- | ---: | ---: | ---: |
| DoF example 546 | 1 | absent | 4 | 5–6 | 7 onward |
| Intermediate 1189 | 1189 | 4–7 | 8 | 9–10 | 11 onward |
| AoM threshold 60085 | 60085 | 4–7 | 8 | 9–10 | 11 onward |

The approval path sets unknown to all ones. Only layouts declaring it
have that slot. For versions through 561 the [same handler](../../source/LoginServer/client.cpp#L471-L488)
also requests World entry after creation. Later versions skip that branch.
The on-screen transition remains unobserved.

## What a player might see

For a cast, [zone code](../../source/WorldServer/zoneserver.cpp#L5773-L5779) chooses an override or
spell data and writes a per-client spell_visual. At 546,
[GetSpellVisualOverride](../../source/WorldServer/client.cpp#L14064-L14079) looks up the 60085
visual, then its message string at the client version. A successful match
substitutes the older ID. Missing mappings retain the input. At 60085
the <= 561 conversion is skipped. Content determines the IDs and client
assets determine rendering. Neither damage nor visual fidelity follows
from the outgoing field alone.

## Observed offline and still missing

The [existing test](../../tests/characterization/login_packet.cpp#L10-L32)
passed in WSL Debug (five assertions). It selects **exact** layouts 1 and
1189 and checks synthetic little-endian Ada payloads of 10 and 14 bytes
via serializeString. It does not negotiate, select by range, test 60085
or exercise transport. Extend #22 coverage with a synthetic opcode map
and production getStruct at 546, 1188/1189 and 60084/60085. Assert selected
layout as well as bytes because the last two layouts share fields. Check
visual conversion at 561/562 with present and absent mappings separately.
Real client presentation and successful sessions remain unverified.
