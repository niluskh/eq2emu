# Server lifecycle and a spell kill

[Code index](index.md) · [Login](LoginServer_Index.md) · [World](WorldServer_Index.md) · [Shared code](Common_Index.md)

**Evidence for #29.** This trace starts at `1b1a078` and includes the
Login listener update from #68. The earlier
[isolated startup assessment](../../tests/integration/startup.md) observed
both Debug programs exit 1 during database initialization with error 2002.
It did not reach successful loading, registration, gameplay or normal
shutdown. The paths below require matching configuration, data and scripts.

## From build target to main loop

[Root CMake](../../CMakeLists.txt#L20) adds the server directories.
[Login](../../source/LoginServer/CMakeLists.txt#L1-L16) lists net.cpp explicitly and builds
`login` with LOGIN. [WorldServer](../../source/WorldServer/CMakeLists.txt#L1-L11) includes net.cpp
through the source glob and builds `eq2world` (Debug `eq2world_debug`)
with WORLD. [Common CMake](../../source/common/CMakeLists.txt#L15-L56) supplies an explicit
Login list and a World glob via interface targets. Check both compile
contexts when changing shared packet or network code.

1. [Login main](../../source/LoginServer/net.cpp#L71-L115) starts logging and calls
   [ReadLoginConfig](../../source/LoginServer/net.cpp#L197-L273) for settings, database initialization
   and versioned opcodes. It initializes web support and parses CommonStructs
   and LoginStructs via [ConfigReader](../../source/common/ConfigReader.cpp#L124-L132).
   [LWorldList::Init](../../source/LoginServer/LWorld.cpp#L1335-L1342) opens the world TCP listener.
   Its return is unchecked here. The [client listener](../../source/LoginServer/LoginListener.h) reports success
   after [EQStreamFactory::Open](../../source/common/EQStreamFactory.cpp#L99). Verify both separately.
2. [Login's loop](../../source/LoginServer/net.cpp#L118-L149) advances [Timer](../../source/common/timer.cpp#L160),
   wraps [popped streams](../../source/common/EQStreamFactory.cpp#L158) in clients with initial
   version zero, checks timeouts and stats, then services clients and
   [LWorldList::Process](../../source/LoginServer/LWorld.cpp#L932).
3. [World main](../../source/WorldServer/net.cpp#L141-L247) initializes both database interfaces,
   reads settings, loads opcodes and requires Common, World, Spawn and Item
   XML layouts before `world.init`. [ThreadedLoad](../../source/WorldServer/net.cpp#L247-L359)
   selects inline loading or [ItemLoad and SpellLoad](../../source/WorldServer/net.cpp#L536-L599).
   The item worker also loads quests, the spell worker loads traits.
   Main loads script metadata and waits for both flags before guilds and houses.
4. [Successful World open](../../source/WorldServer/net.cpp#L362-L401) sets `world_loaded`, loads
   broker data and starts peer polling. A primary loads special zones.
   [The loop](../../source/WorldServer/net.cpp#L422-L506) handles active and pending streams, then
   calls [World::Process](../../source/WorldServer/World.cpp#L359-L390), client processing and
   [LoginServer::Process](../../source/WorldServer/LoginServer.cpp#L160) in order. World gates
   time, Lua and periodic saves behind a 1000 ms clock check. Interserver
   ticks ping databases and can schedule primary reconnect to Login.
   An open client port alone cannot establish that connection.

## Follow one local NPC

[ZoneList::GetZone](../../source/WorldServer/World.cpp#L712-L820) can reuse or route a zone to a
peer. On the local creation path it allocates a ZoneServer, fills
[zone metadata](../../source/WorldServer/WorldDatabase.cpp#L3069) and calls [Init](../../source/WorldServer/zoneserver.cpp#L302-L409).
[ZoneLoop](../../source/WorldServer/zoneserver.cpp#L8030-L8050) runs Process independently of World.
[Zone loading](../../source/WorldServer/zoneserver.cpp#L1675-L1715) loads loot, waits on a loading
map, reloads transporters and calls [LoadSpawns](../../source/WorldServer/WorldDatabase.cpp#L3657)
for placement records. [ProcessSpawnLocations](../../source/WorldServer/zoneserver.cpp#L2715-L2750)
consults instance removals or persisted spawns. A [weighted NPC choice](../../source/WorldServer/zoneserver.cpp#L2570-L2617)
can call AddNPCSpawn and dispatch spawn or respawn unless the result is omitted.

Assume a scripted damaging spell lands on that NPC and proves lethal.

1. The zone [ticks spells](../../source/WorldServer/zoneserver.cpp#L1790) and [forwards casts](../../source/WorldServer/zoneserver.cpp#L6806)
   to [SpellProcess](../../source/WorldServer/SpellProcess.cpp#L1057). The [LuaSpell overload](../../source/WorldServer/SpellProcess.cpp#L546-L581)
   calls into Lua. A script using [SpellDamage](../../source/WorldServer/LuaFunctions.cpp#L1867-L1951)
   can re-enter [Entity::SpellAttack](../../source/WorldServer/Combat.cpp#L474-L513).
2. [DamageSpawn](../../source/WorldServer/Combat.cpp#L1065-L1244) can invoke [Entity::KillSpawn](../../source/WorldServer/Combat.cpp#L1447-L1487),
   which hands the death to [ZoneServer::KillSpawn](../../source/WorldServer/zoneserver.cpp#L5093-L5142).
   The loot branch checks player participation, encounter state and the
   most hated entity, taking group loot options when available.
   [AddLoot](../../source/WorldServer/zoneserver.cpp#L2804-L2932) rolls table drops.
   [Spawn::AddLootItem](../../source/WorldServer/Spawn.h#L959-L968) copies a resolved
   [master item](../../source/WorldServer/Items/Items.cpp#L822) into loot. This does not award inventory.
3. [Kill credit](../../source/WorldServer/zoneserver.cpp#L5247) goes through
   [Client::CheckPlayerQuestsKillUpdate](../../source/WorldServer/client.cpp#L7086-L7098) and
   [Player::CheckQuestsKillUpdate](../../source/WorldServer/Player.cpp#L4976-L4984) to
   [Quest::CheckQuestKillUpdate](../../source/WorldServer/Quests.cpp#L556). The client sends
   updates for matching quests. Separately, [death dispatch](../../source/WorldServer/zoneserver.cpp#L5334)
   maps to [death](../../source/WorldServer/zoneserver.cpp#L3294-L3296) in
   [RunSpawnScript](../../source/WorldServer/LuaInterface.cpp#L2780). Actual callbacks, drops and
   credit depend on content and encounter state.

## Normal stop

SIGINT reaches [Login CatchSignal](../../source/LoginServer/net.cpp#L194) or [World CatchSignal](../../source/WorldServer/net.cpp#L678-L696)
and clears the respective RunLoops flag. [Login](../../source/LoginServer/net.cpp#L151-L154) closes
the stream factory and [removes worlds and the listener](../../source/LoginServer/LWorld.cpp#L836-L846).
[World](../../source/WorldServer/net.cpp#L510-L533) stops peer polling, asks
[ShutDownZones](../../source/WorldServer/World.cpp#L1796-L1812) to signal zones and wait for an empty
list, then releases Lua and the timeout timer, closes streams, frees opcode
managers and stops logging. The wait has no local deadline. Measure zone
drain separately in an isolated positive fixture before proposing shutdown
changes. Source order alone gives no bound on completion.
