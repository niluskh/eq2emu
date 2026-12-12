# Offline workload measurements

[Lifecycle](ServerLifecycle.md) · [Database writes](Persistence.md) · [Startup prerequisites](../../tests/integration/startup.md)

## Measured slice of spawn movement (#32)

[Movement code](../../source/WorldServer/Zone/mob_movement_manager.cpp#L145) passes X, Z, Y and
heading to [DistanceNoZ](../../source/WorldServer/Zone/position.cpp#L88-L90). This measures only
that ground-plane calculation plus indexing, call and accumulation in a
single thread. It excludes spawn construction, AI, navigation and packets.

Source `1b1a078`, WSL2 Linux 6.18.58.1, i9-12900KF, 24 visible logical CPUs,
16,231,380 KiB guest MemTotal, GCC 15.2.0, GLM 1.0.1. Standalone optimized
C++17 build, no LTO, no affinity or frequency controls. The Debug
[movement test](../../tests/characterization/movement.cpp) passed all four
assertions first. Reuse its four point pairs in order, five million cycles
per process. One discarded process warms the host, then nine fresh runs.
Each checked 27,500,000 as the sum of 20,000,000 results. Disassembly
confirmed the vec4 call inside the loop.

| Run | Process CPU ms | Elapsed ms | Peak RSS KiB | Scalar new calls |
| ---: | ---: | ---: | ---: | ---: |
| 1 | 32.674 | 32.677 | 3588 | 0 |
| 2 | 32.796 | 32.799 | 3720 | 0 |
| 3 | 32.710 | 32.713 | 3748 | 0 |
| 4 | 32.623 | 32.625 | 3584 | 0 |
| 5 | 32.868 | 32.870 | 3588 | 0 |
| 6 | 32.672 | 32.675 | 3720 | 0 |
| 7 | 32.742 | 32.749 | 3596 | 0 |
| 8 | 33.001 | 33.003 | 3584 | 0 |
| 9 | 32.870 | 32.873 | 3720 | 0 |

Median CPU 32.742 ms (range 32.623–33.001), about 1.64 ns per iteration.
Median elapsed 32.749 ms. Median process high-water RSS 3596 KiB includes
startup and libraries. Timing brackets the loop, excluding process launch.
The linker wrapper counts only direct scalar operator new references in
linked objects during the loop. It misses malloc, array and aligned forms
and shared-library internals. No database code participates, so query
cost is unmeasured. These repeated hot inputs cannot rank server costs.

### Repeat from the checkout root in Bash

Output columns match the table after the run number. Stop on any nonzero exit.

```bash
set -e
mkdir -p build/research
cat > build/research/move.cpp <<'CPP'
#include "position.h"
#include <cstdio>
#include <ctime>
#include <chrono>
#include <sys/resource.h>
static unsigned long allocations;
extern "C" void* __real__Znwm(size_t);
extern "C" void* __wrap__Znwm(size_t n) {
    ++allocations;
    return __real__Znwm(n);
}
int main() {
    using Clock = std::chrono::steady_clock;
    const glm::vec4 start(-1,-2,10,90);
    const glm::vec4 ends[] = {{2,2,80,180}, start,
                              {-1,-2,-10,270}, {-1,-2.5f,10,90}};
    const auto t = Clock::now();
    const auto cpu = std::clock();
    const auto before = allocations;
    double sum = 0;
    for (unsigned i = 0; i < 20000000; ++i)
        sum += DistanceNoZ(start, ends[i % 4]);
    const auto count = allocations - before;
    const double ms = 1000.0 * (std::clock()-cpu) / CLOCKS_PER_SEC;
    const double wall = std::chrono::duration<double,std::milli>(
        Clock::now()-t).count();
    rusage usage{};
    if (getrusage(RUSAGE_SELF,&usage) || sum != 27500000) return 1;
    std::printf("%.3f %.3f %ld %lu\n", ms, wall, usage.ru_maxrss, count);
}
CPP
zone=source/WorldServer/Zone
g++ -std=c++17 -O3 -DNDEBUG -ffunction-sections -fdata-sections -I"$zone" \
    build/research/move.cpp "$zone/position.cpp" -Wl,--gc-sections \
    -Wl,--wrap=_Znwm -o build/research/move
build/research/move >/dev/null
for i in {1..9}; do build/research/move; done
```

## Blocked server scenarios and proposed controls

Use the [positive fixture](../../tests/integration/startup.md) first.
Missing inputs include pinned SQL snapshots, matching scripts and maps,
a disposable registered world and a synthetic session driver. Hold build,
content hashes, rules and random seed fixed. Restore the same snapshot
for each independent run. Use one warm-up and nine recorded runs per case.
Keep cold and reused zones separate. Record CPU and peak RSS per process,
allocation counts and bytes in a separate profiler pass, and statement
counts, rows and latency by operation on the disposable database. Capture
queue drain separately from request latency. Report medians and ranges.

| Case | Fixed input and measurement boundary | Additional fixture needed |
| --- | --- | --- |
| [Zone load](../../source/WorldServer/World.cpp#L805-L820) | One local zone, 100 placements. Time GetZone through completed loading and first admitted client. Check placement count and query totals. | Known map, scripts and expected active spawn set |
| [Spawn tick](../../source/WorldServer/zoneserver.cpp#L1875) | Same zone, 100 NPCs idle then following fixed routes. Measure 1000 SpawnProcess iterations per case and verify final positions. | Deterministic routes, tick clock and AI settings |
| [Combat](../../source/WorldServer/Combat.cpp#L1065) | One player, one NPC, fixed spell and HP. Reset after each of 100 kills. Measure cast to death and count callbacks and quest updates. | Script, resist settings and expected damage trace |
| [Loot eligibility](../../source/WorldServer/zoneserver.cpp#L5113-L5136) | Repeat kills with player participation on/off, locked versus unlocked, fixed group options and guaranteed single drop. Check generated items separately from awards and saves. | Controlled hate, encounter state, loot table and item |
| [Concurrent sessions](../../source/WorldServer/net.cpp#L422-L485) | 1, 10 and 50 simulated players in the same zone, one movement action per second each for 60 s. Count completed actions, latency percentiles and saves through drain. | Offline clients, separate synthetic characters and a known save cadence |

No server run or extrapolation from the arithmetic loop supports a
performance priority. Compare these scenarios before selecting changes.
