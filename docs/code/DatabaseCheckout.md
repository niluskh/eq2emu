# Return the World database checkout on every exit

**Decision for [#35](https://github.com/niluskh/eq2emu/issues/35).**
Recommend one C++17 scope guard in `Database::RunAsyncQueries`. It should
return a borrowed instance to the pool exactly once. Leave the pool,
query objects and worker scheduling under their existing owners. This is
a design decision only. No production behavior changes here.

## Evidence at 2ac05e9

The [lifetime map](Lifetimes.md) identifies the worker's lock boundaries.
The [persistence trace](Persistence.md) follows character saves into that
worker. The resource here is the right to use one pool entry for a batch.

| Stage | Current contract |
| --- | --- |
| Acquire | The [WORLD worker](../../source/common/database.cpp#L370-L375) calls [FindFreeInstance](../../source/common/database.cpp#L464-L489) before checking the queue. Under DBInstanceMutex it marks an idle entry busy or adds a new WorldDatabase with its busy flag set. |
| Borrow | The [worker drains the queue](../../source/common/database.cpp#L382-L401) into a local batch, unlocks and lends the same pointer to [Query::RunQueryAsync](../../source/common/database.cpp#L281-L283). That call uses the instance without taking ownership. The worker retires the queries separately. |
| Return | [FreeDBInstance](../../source/common/database.cpp#L515-L520) clears the busy flag under DBInstanceMutex. The [normal call](../../source/common/database.cpp#L403-L418) precedes the active-query check and any follow-up worker. |
| Destroy | The [database destructor](../../source/common/database.cpp#L216-L247) calls [PurgeDBInstances](../../source/common/database.cpp#L491-L501) to delete the objects. The worker must never delete its checkout. |

**Confirmed in source.** The [no-queue branch](../../source/common/database.cpp#L375-L380)
releases DBAsyncMutex and returns without clearing the busy flag. This
leaves that entry unavailable for reuse on this path. The source does
not establish how often this happens, whether it occurs in a normal
session, or a measured connection or memory cost. Pool destruction is
distinct from returning capacity during operation.

## Proposed boundary

A second explicit FreeDBInstance after the early unlock would cover the
two current exits. Prefer one local guard so later returns share the same
cleanup. A `std::unique_ptr<Database, decltype(put_back)>` with a custom
deleter capturing the owning Database can call its
[private FreeDBInstance](../../source/common/database.h#L75-L85). Use the borrowed pointer
via `get()`. The default deleter would destroy a pool-owned object.

Start the guard at the existing acquisition. End its inner scope where
the normal release is today, before LocalIsActiveQuery. Keep the early
unlock before return and remove the old manual release. This preserves
the order of pool and queue locks and the timing of normal reuse.
Moving acquisition under the queue lock would introduce pool work and
potential connection setup inside that critical section.

**Stop conditions.** Before implementation, establish that the pool
outlives each guard and that returning a valid entry cannot throw.
Do not use the guard to infer safe teardown of detached workers or
exception safety of manually locked regions. If either precondition
requires new synchronization, defer that change for separate review.
Keep LOGIN, public signatures, SQL, query order, packets and Lua
ownership unchanged. The [earlier correctness work](https://github.com/niluskh/eq2emu/pull/11)
and [lookup optimizations](https://github.com/niluskh/eq2emu/pull/14)
did not change this checkout contract.

## Isolated verification

A standalone C++17 model used one fake slot, a busy flag, checkout and
return counters, and a custom deleter that checked slot identity and
that the simulated queue lock was clear. It ran a batch, an early return
and another batch on the same slot. GCC 15.2 passed all assertions, with
three checkouts, three returns and two work increments. This checks
scope timing only. It exercised no server, worker thread or database.

For a future patch, repeat those cases through the actual guard using
a fake return callback. Assert after each case that the slot is idle,
that exactly one return followed the queue unlock, and that no object
was destroyed. On the work path assert that the return precedes the
follow-up check. The early return must perform no query work. Require
both server builds and the [offline suite](../../tests/README.md) to
pass. These checks cannot establish runtime frequency or pool lifetime
during shutdown.
