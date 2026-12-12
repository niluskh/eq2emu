# Readability review for issue #17

All locations below refer to `source/` at baseline
`131cd500fc502a404b250ca1f5f9708f02b16e47` on develop.
Both scans used Ubuntu WSL, Clang-Tidy 21.1.8 and the C++17 Debug
Unix Makefiles profile. Compare only these two checks across the same
scope. The standard CI job selects different checks.

| Check | Before | Fixed | Retained |
| --- | ---: | ---: | ---: |
| readability-redundant-string-init | 109 | 109 | 0 |
| readability-redundant-declaration | 29 | 25 | 4 |

## Reproduce

Follow the [build prerequisites and scope](static-analysis.md). Run
these commands at each revision in a separate checkout. The temporary
wrapper selects only the two checks and keeps the project header filter.

```bash
set -e
b=cmake-build-wsl-debug
cmake -S . -B "$b" -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Debug
export TIDY=clang-tidy-21
"$TIDY" --version
cat > "$b/tidy17" <<'EOF'
#!/bin/sh
exec "$TIDY" --checks='-*,readability-redundant-declaration,readability-redundant-string-init' "$@"
EOF
chmod +x "$b/tidy17"
"$b/tidy17" -p "$b" --list-checks source/LoginServer/net.cpp
"$b/tidy17" -p "$b" --verify-config source/LoginServer/net.cpp
python3 tools/clang-tidy.py "$b" --tool "$PWD/$b/tidy17" -j4 \
  > "$b/report.md" 2> "$b/sites.log"
"$b/tidy17" -p "$b" source/LoginServer/Character.cpp
```

The runner processed 120 distinct first-party sources from 153 commands
for 123 files, including both common variants and headers through their
includers. Generated trees and the bundled xmlParser, string_util and
raycast_mesh implementations are excluded. The empty Character wrapper
outside the database was also checked separately.

## Retained declarations

- `common/MiscFunctions.h:92` declares the project's `strlcpy` implementation.
  The local libc also declares it in `string.h`. Platforms without that
  declaration still need the project prototype.
- `LoginServer/net.h:27` and `WorldServer/net.h:44` each expose their
  server's `CatchSignal` independently of the optional debug macros.
  `common/debug.h:52` also needs the prototype when its `ThrowError`
  fallback calls the handler without either server header. Include order
  determines which prototype looks redundant. Keep all three to avoid
  coupling common code to a specific server.

## Removed declarations

- `configReader` comes from `LoginServer/PacketHeaders.h:19`.
- `EQOpcodeManager` and the world server's `net` now have one declaration
  each beside their types in `common/opcodemgr.h` and `WorldServer/net.h`.
  The latter replaces the declaration in `WorldServer/zoneserver.h:54`,
  which includes `net.h`. The definitions stay in their original files.
- `master_item_list` comes from `WorldServer/Items/Items.h:36`.
  `WorldServer/net.cpp` did not use it.
- `database`, `zone_list` and `peer_manager` were already declared or
  defined earlier in the same file at `WorldServer/Entity.cpp:43`,
  `WorldServer/World.cpp:80,102` and `WorldServer/Web/WorldWeb.cpp:34`.

| Symbol | Baseline sites |
| --- | --- |
| `EQOpcodeManager` | `LoginServer/client.cpp:40`, `WorldServer/Commands/Commands.h:36`, `common/EQPacket.cpp:36`, `common/PacketStruct.h:32` |
| `configReader` | `LoginServer/LWorld.cpp:54`, `LoginServer/client.cpp:41` |
| `database` | `WorldServer/Entity.cpp:3465` |
| `master_item_list` | `WorldServer/Entity.cpp:37`, `WorldServer/Items/Items.cpp:48`, `WorldServer/LuaFunctions.cpp:51`, `WorldServer/Player.cpp:46`, `WorldServer/Recipes/Recipe.cpp:31`, `WorldServer/Recipes/RecipeDB.cpp:32`, `WorldServer/Trade.cpp:9`, `WorldServer/WorldDatabase.cpp:61`, `WorldServer/client.cpp:108`, `WorldServer/net.cpp:116` |
| `net` | `WorldServer/LoginServer.cpp:74`, `WorldServer/Web/HTTPSClient.cpp:40`, `WorldServer/Web/HTTPSClientPool.cpp:35`, `WorldServer/Web/PeerManager.cpp:28`, `WorldServer/client.cpp:103` |
| `peer_manager` | `WorldServer/World.cpp:104` |
| `zone_list` | `WorldServer/Web/WorldWeb.cpp:39`, `WorldServer/World.cpp:99` |

## Empty strings

Default construction produces an empty C++17 string. Only literal
empty initializers were removed, preserving storage duration, types
and declaration order. Each line lists the column of every finding
on that line after the colon.

| File | Baseline line:column |
| --- | --- |
| `WorldServer/Commands/Commands.cpp` | 1319:14, 3336:11, 3362:11, 3381:11, 3405:11 |
| `WorldServer/Commands/CommandsDB.cpp` | 39:9, 62:9 |
| `WorldServer/GroundSpawn.cpp` | 500:9, 529:9, 544:9 |
| `WorldServer/LuaFunctions.cpp` | 651:9, 7874:13, 7966:13 |
| `WorldServer/NPC.cpp` | 429:10 |
| `WorldServer/Player.cpp` | 1592:18 |
| `WorldServer/PlayerGroups.cpp` | 348:14, 819:14, 1648:14 |
| `WorldServer/Quests.cpp` | 1271:10 |
| `WorldServer/Spawn.cpp` | 2572:15, 4287:9 |
| `WorldServer/Spells.cpp` | 944:18 |
| `WorldServer/Web/HTTPSClientPool.cpp` | 47:14, 47:28, 51:14, 51:29, 51:52, 114:14, 158:14, 158:26, 158:40, 158:49, 218:15, 218:27, 297:14, 545:16, 545:31, 545:54 |
| `WorldServer/Web/PeerManager.cpp` | 175:14, 357:14 |
| `WorldServer/Web/WorldWeb.cpp` | 172:14, 415:14, 416:14, 419:14, 549:14, 550:14, 550:28, 652:14, 706:19, 746:14, 746:26, 746:40, 746:49, 900:14, 900:26, 901:14, 1136:14, 1186:14, 1186:32, 1234:14, 1279:14, 1437:14, 1510:14, 1614:14, 1696:14, 1697:14 |
| `WorldServer/World.cpp` | 812:18, 3249:9 |
| `WorldServer/WorldDatabase.cpp` | 965:14, 1262:14, 1368:14, 1486:14, 1577:14, 1940:14, 2336:9, 3340:9, 3708:14, 3735:9, 3828:14, 3981:14, 4065:14, 4102:14, 4150:9, 4182:9, 4461:9, 5775:11, 5778:11, 5847:9, 6893:9, 6894:9, 7296:14 |
| `WorldServer/client.cpp` | 4745:12, 6029:9, 6068:10, 6633:10, 6722:10, 6813:10, 9956:12, 10704:18, 10856:9, 12895:14, 12962:14, 13537:14 |
| `WorldServer/net.cpp` | 736:15, 737:15, 816:17, 817:17, 818:17 |
| `common/Web/WebServer.cpp` | 56:20 |
