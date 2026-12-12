# Threads and object lifetimes

[Lifecycle](ServerLifecycle.md) · [Queued persistence](Persistence.md) · [Workload fixtures](Workloads.md)

For #33, **high** means a direct call, declaration or local lock sequence
at `1b1a078`. **Medium** means an inferred responsibility across functions.
**Open** means the inspected path does not establish a lifetime guarantee.
All traces below concern WorldServer. They describe normal branches,
without assuming that every worker has completed when a list becomes empty.

## Who holds what?

### Zone and workers

**High.** [GetZone](../../source/WorldServer/World.cpp#L805-L820) creates the local ZoneServer.
[Init](../../source/WorldServer/zoneserver.cpp#L302-L310) publishes it to the [zone list](../../source/WorldServer/World.cpp#L695-L711)
before starting [detached Linux threads](../../source/WorldServer/zoneserver.cpp#L401-L408).
[ZoneLoop and SpawnLoop](../../source/WorldServer/zoneserver.cpp#L8030-L8078) receive the same pointer.
ZoneLoop runs [Process](../../source/WorldServer/zoneserver.cpp#L1597), including
[client work](../../source/WorldServer/zoneserver.cpp#L3730-L3811), and deletes the zone after
Process stops. SpawnLoop marks itself active, runs [SpawnProcess](../../source/WorldServer/zoneserver.cpp#L1875-L1995)
for range, movement and deletion work, then clears its activity flag on
normal exit. **Medium.** Treat the registry as a lookup mechanism and
ZoneLoop as responsible for final deletion on this local path.

### NPC and pending work

**High.** [GetNewNPC](../../source/WorldServer/zoneserver.h#L1062-L1067) copies a template for
[AddNPCSpawn](../../source/WorldServer/zoneserver.cpp#L2995-L3079).
[AddSpawn](../../source/WorldServer/zoneserver.cpp#L3540-L3564) queues a pointer.
[ProcessPendingSpawns](../../source/WorldServer/zoneserver.cpp#L9287-L9315) publishes it by ID and
updates secondary indexes. Both [loading](../../source/WorldServer/zoneserver.cpp#L1731-L1746)
and [steady processing](../../source/WorldServer/zoneserver.cpp#L1963-L1986) can drain additions.
[RemoveSpawn](../../source/WorldServer/zoneserver.cpp#L4718-L4800) clears client references and
conditionally queues deletion. [AddPendingDelete and DeleteSpawns](../../source/WorldServer/zoneserver.cpp#L1504-L1585)
use a deadline unless forced, invalidate Lua references, remove spell and
movement associations where applicable, erase indexes and then delete.
**Open.** Elapsed delay alone cannot establish that all borrowers finished.

### World client and player

**High.** [World main](../../source/WorldServer/net.cpp#L432-L469) creates a Client for an active
stream. [Construction](../../source/WorldServer/client.cpp#L179-L185) pairs it with a new Player and
back-pointer. [ClientList::Add](../../source/WorldServer/client.cpp#L4119-L4123) registers the client.
[Successful login](../../source/WorldServer/client.cpp#L12264-L12279) marks it for removal from the
main list, [adds it to the zone](../../source/WorldServer/zoneserver.cpp#L3594-L3603) and registers
the name. [Remove](../../source/WorldServer/client.cpp#L4247-L4252) defaults to
[no deletion](../../source/WorldServer/client.h#L928). [ClientList::Process](../../source/WorldServer/client.cpp#L4180-L4210)
erases the entry and skips deletion for that handoff. The
[player enters the spawn queue](../../source/WorldServer/client.cpp#L793) separately.

A [same-version linkdead restoration](../../source/WorldServer/client.cpp#L12216-L12248) can swap
players between clients. [SetPlayer](../../source/WorldServer/client.cpp#L13315-L13321) updates
the back-pointer. During [zoning](../../source/WorldServer/client.cpp#L4265-L4280) removal passes
delete_spawn=false. [Zone removal](../../source/WorldServer/zoneserver.cpp#L3683-L3703) also uses
false, clears a matching back-pointer and schedules client deletion via
[MutexList](../../source/WorldServer/MutexList.h#L187-L204) and [HandleDeletes](../../source/WorldServer/MutexHelper.h#L141-L193).
[Client destruction](../../source/WorldServer/client.cpp#L252-L327) releases a remaining stream
and clears the player pointer. [Zone cleanup](../../source/WorldServer/zoneserver.cpp#L558-L586)
distinguishes players from other spawns. **Open.** These calls do not
establish who ultimately destroys each [Player](../../source/WorldServer/Player.cpp#L143)
on every early exit, transfer or reconnect. Do not infer a leak from one path.

## Lock order observed at individual sites (high)

| Site | Acquisition and release |
| --- | --- |
| [Main client iteration](../../source/WorldServer/client.cpp#L4180-L4207) | MClients read spans client processing. It is released before write acquisition for erase. |
| [Zone admission](../../source/WorldServer/zoneserver.cpp#L3594-L3603) | MClientList write surrounds [DecrementIncomingClients](../../source/WorldServer/zoneserver.cpp#L291-L300) taking MIncomingClients write. connected_clients.Add follows unlock. |
| [Spawn tick](../../source/WorldServer/zoneserver.cpp#L1882-L1915) | MMasterSpawnLock write encloses MSpawnList read for range work. |
| [Pending additions](../../source/WorldServer/zoneserver.cpp#L9287-L9315) | Release MPendingSpawnListAdd write before acquiring MSpawnList write per insertion. Check range after releasing the list. |
| [Deletion](../../source/WorldServer/zoneserver.cpp#L1512-L1574) | Snapshot under MSpawnDeleteList write, release before MSpawnList write, release that before deletion. |
| [Zone destructor](../../source/WorldServer/zoneserver.cpp#L192-L245) | Release the initial master spawn lock before waiting. Later acquire MMasterZoneLock then MMasterSpawnLock write and release in reverse. |
| [Database worker](../../source/common/database.cpp#L371-L401) | DBAsyncMutex write precedes per-ID write. Both are released before executing the local batch. |

These are local observations. They neither define a global lock order nor
prove the absence of contention or cycles.

## Shutdown assumptions and validation priorities

[World shutdown](../../source/WorldServer/net.cpp#L510-L519) waits in [ShutDownZones](../../source/WorldServer/World.cpp#L1796-L1812)
for registry drain before releasing Lua. [Shutdown](../../source/WorldServer/zoneserver.h#L584)
sets an [atomic flag](../../source/WorldServer/zoneserver.h#L938). The destructor polls
[volatile worker fields](../../source/WorldServer/zoneserver.h#L397-L399), cleans up spawns and
[unregisters before clearing remaining zone references](../../source/WorldServer/zoneserver.cpp#L274-L281).
Those activity fields alone do not provide a thread join. No concurrent
failure was observed. Priorities reflect dependency order, not measured risk.

1. **Worker completion.** In an isolated fixture record worker start, last
   zone access, removal and destructor completion during normal stop, both
   empty and populated. Verify dependency lifetimes through the last access.
2. **Player ownership.** Trace synthetic object IDs across initial login,
   zoning, reconnect and camp. Reconcile creation, back-pointer changes and
   final destruction after deferred queues drain.
3. **Pending spawns.** Count queued, published, retired and deleted IDs in
   one deterministic zone. Check index and callback cleanup before release.
   Collect lock wait times before considering changes to lock granularity.

## Observed diagnostic support

On WSL2, GCC 15.2 and CMake 4.2.3 built the [offline unit target](../../tests/CMakeLists.txt#L4-L14)
with [Catch2 3.8.1](../../tests/README.md) in separate Debug directories.
Each run passed five cases and 29 assertions without sanitizer reports.
Dynamic linkage showed libasan.so.8 plus libubsan.so.1, and separately
libtsan.so.2. Reproduce after preparing the local Catch prefix.

```bash
set -e
for san in address,undefined thread; do
    dir=build/check-$san
    cmake -S . -B "$dir" -G Ninja -DCMAKE_BUILD_TYPE=Debug \
        -DBUILD_TESTING=ON -DCMAKE_PREFIX_PATH="$PWD/build/catch" \
        -DCMAKE_CXX_FLAGS="-fsanitize=$san -fno-omit-frame-pointer"
    cmake --build "$dir" --target eq2emu_tests -j3
    "$dir/eq2emu_tests"
done
```

This checks instrumented timer, race-label and movement cases only.
Server linkage, zone workers, queue drain and all three hypotheses remain
untested. Retain the focused checks above and defer ownership rewrites
until a controlled run identifies an actual failure or cost.
