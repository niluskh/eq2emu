# Database ownership and persistence

[Lifecycle](ServerLifecycle.md) · [Login schema](../logindb_schema.md) · [World schema](../worlddb_schema.md)

**Scope of #30.** These are code paths at `1b1a078` and documented keys.
No database was queried. [Setup](../../README.md#L65-L93) imports
eq2emuls.sql into eq2ls and eq2emu.sql into eq2emu. Local INI files
select connections, server settings govern account creation, and external
scripts reference imported content. Runtime rows change independently.

## Login owns identity and the character list

[Login client](../../source/LoginServer/client.cpp#L198-L247) passes the configured creation flag to
[LoadAccount](../../source/LoginServer/LoginDatabase.cpp#L623-L650). It looks up an
[account](../database/login/account.md) by name and credential match.
Unique Name supports a single identity. If enabled and the name is absent,
it inserts and retries once with creation disabled. On success the client
uses account.id to update [IP](../../source/LoginServer/LoginDatabase.cpp#L989) and
[client version](../../source/LoginServer/LoginDatabase.cpp#L1048).

[LoadCharacters](../../source/LoginServer/LoginDatabase.cpp#L222-L230) selects nondeleted
[login_characters](../database/login/login_characters.md) by account_id,
joining server_id to [login_worldservers.id](../database/login/login_worldservers.md).
ServerIDX starts with account_id then server_id and char_id. It is not
declared unique. [SaveCharacter](../../source/LoginServer/LoginDatabase.cpp#L401-L413) takes a
World character ID. Keep that char_id and server context distinct from
the list row's own id. Cross-server agreement is an application assumption.

## World owns the saved character

A [zone transition](../../source/WorldServer/client.cpp#L669-L677) can call [Client::Save](../../source/WorldServer/client.cpp#L5349-L5375).
Zero character ID, disabled saves or an unready client short-circuit it.
With a zone, it records a save timestamp and calls [WorldDatabase::Save](../../source/WorldServer/WorldDatabase.cpp#L4527-L4558).
That checks player information, prefers a pending zoning destination when
available and queues separate updates for [characters](../database/world/characters.md)
by primary id (name, zone, position) and [character_details](../database/world/character_details.md)
by char_id (HP, power, stats). Inventory and spell effects have separate calls.

[AddQueryAsync](../../source/common/database.cpp#L251-L279) copies each query into a
[queue keyed by character ID here](../../source/common/database.cpp#L421-L445).
[RunAsyncQueries](../../source/common/database.cpp#L371-L400) executes queued work. The
timestamp does not confirm commit or atomicity across tables.
[LoadCharacterStats](../../source/WorldServer/WorldDatabase.cpp#L1693-L1700) reads details by char_id.
Unique CharIDX and a cascading foreign key to characters.id allow at most
one matching row but do not require one. An UPDATE cannot create it.

## World reads imported item templates for Lua

[LoadItemList](../../source/WorldServer/Items/ItemsDB.cpp#L1033-L1056) selects all [items](../database/world/items.md)
or filters by primary id. ItemNameIDX is unrelated to that predicate.
[AddItem](../../source/WorldServer/Items/Items.cpp#L901-L910) replaces the cached entry by item ID.
The [Lua registration](../../source/WorldServer/LuaInterface.cpp#L1419) binds
[AddQuestPrereqItem](../../source/WorldServer/LuaFunctions.cpp#L3669-L3686), which looks up a
[master item](../../source/WorldServer/Items/Items.cpp#L822) in memory, copies it and attaches
the requested quantity (zero becomes one) to the quest. A missing template
skips the addition. This path neither writes items nor grants inventory.

## Migration and integrity checks still needed

The [update instructions](../../README.md#L217-L218) call for review and
testing on a disposable copy. No tracked SQL migration chain accompanies
these schema pages at this revision. Record dump and update versions,
compare actual DDL and indexes before and after each update, and check
plans for the account and character reads before adding indexes. On
synthetic rows, test duplicate names, orphaned list entries, missing
details, save then reload after queue drain, and missing quest item IDs.
Verify rollback or restore independently. No deployed constraints, query
plans, durability or script outcomes have been established here.
