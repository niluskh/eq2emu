# Loot characterization

## Observed boundary

At `3e11538`, `source/WorldServer/zoneserver.cpp` contains both stages.
`ZoneServer::GetSpawnLootList` (8505) returns no tables while reloading.
It appends spawn-specific tables, then tests level, racial and zone entries.
A 0..0 range is unrestricted. Other bounds are inclusive. Tier zero removes
the tier requirement. The three Lua criteria can veto or override database
eligibility. A table ID in this result does not imply an item award.

`ZoneServer::AddLoot` (2804) distinguishes spawn and death, looks up
eligible tables (2831), checks coin and table chances, shuffles the shared
drop vector and applies a weighted roll. Quest, group, duplicate-item and
item-limit checks affect which items reach the NPC. The shuffle uses
`Timer::GetCurrentTime2()` while chance draws use process-global `rand()`.
Setting a single RNG seed cannot freeze both.

## Fixed offline examples

A temporary C++17 harness compiled the unchanged GetSpawnLootList method
and the AddLoot loop starting at `if(loot_tables.size() > 0)` against
in-memory stand-ins. This is a bounded experiment, not a linked zone test.
The following fixtures describe the inputs for repeating it.

Use a fresh zone (ID 1, no reload or script), spawn ID 3, race 0 and no
spawn, racial or zone entries. Supply one level entry for table 77 with
levels 10 through 20 and required tier 2. Use the spawn path with no killer,
no coins, a 100 percent table chance, a one-item cap and one 100-weight
drop (item 42, one charge, no quest, no duplicate). Record AddLootItem calls.

| Level | Tier | Table IDs | Awarded item IDs |
| --- | --- | --- | --- |
| 9 | 2 | none | none |
| 10 | 2 | 77 | 42 |
| 20 | 2 | 77 | 42 |
| 21 | 2 | none | none |
| 15 | 1 | none | eligibility only |

All rows matched for seeds 0 through 99 with the shuffle clock held at
zero. One candidate makes order irrelevant. This does not establish
multi-item probabilities, death behavior, Lua results or real persistence.

## Proposed follow-up for review

There is no standalone production fixture for the zone, global world,
script interpreter and group state. Avoid maintaining a second copy of
the selection loop in CTest. First isolate the level/tier predicate with
the existing Lua decision supplied by the caller. Then expose the ordered
candidates and existing chance draws as inputs to a single selection step.
Keep random draws, shuffle order, skip decisions, tally updates and NPC
writes in their existing sequence. Validate the examples above before
considering more complex distributions or the rarity options in #43.
