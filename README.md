# EQ2Emu – Linux Installation & Setup Guide

This guide walks you through compiling, installing, and running an **EverQuest II Emulator** server on Linux.

---

## 🛠️ Pre-Requisites

- A C++17 compiler, CMake 3.20 or newer and Ninja or GNU Make.
- See [Linux and WSL2 build dependencies](docs/build-dependencies.md) for the Ubuntu package list, pinned Recast checkout and verified tool versions.
- A populated MariaDB server is required for running the servers. Compilation and offline tests only need development libraries.

---

## Contributor quick start

Clone your fork and enter its root. On Windows, run these commands inside Ubuntu WSL2.

```bash
git clone --branch develop https://github.com/niluskh/eq2emu.git my-server
cd my-server
```

Follow the [build guide](docs/build-dependencies.md), then run the [offline tests](tests/README.md) and [static analysis](docs/static-analysis.md). Building and testing require no server installation. Stop before staging binaries unless you intend to prepare a runtime directory. See [AGENTS.md](AGENTS.md) for repository conventions.

## ⚙️ Compilation & Installation

### Terminal

With dependencies available, run the Release preset from the repository root. CMake searches for installed fmt and Recast Navigation packages and falls back to checkouts named `fmt` and `recastnavigation` next to this repository.

```bash
cmake --preset release
cmake --build --preset release
cmake --install build/release --prefix "$PWD/server"
```

Use `cmake --preset debug` and `cmake --build --preset debug` for a Debug build. Select a single target with `--target Login` or `--target WorldServer`. Login produces `login` in both configurations. WorldServer produces `eq2world` in Release and `eq2world_debug` in Debug.

To use checkouts in another location, pass `-DEQ2EMU_FMT_SOURCE_DIR=/path/to/fmt` and `-DEQ2EMU_RECAST_SOURCE_DIR=/path/to/recastnavigation` when configuring. To use GNU Make, configure a separate directory with `cmake -S . -B build/make -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release`.

CMake builds outside the source directories and stages binaries through `cmake --install`. It discovers dependencies without editing the Makefiles and links the Lua 5.4 C library and Recast Navigation's Detour target. As with the Makefiles, Login includes debug symbols in both configurations, WorldServer includes them in Debug, and builds use native CPU optimization by default. Configure with `-DEQ2EMU_NATIVE_ARCH=OFF` for binaries that need to run on other CPUs.

See [C++ static analysis](docs/static-analysis.md) for the Clang-Tidy workflow and initial warning counts.

### CLion

1. Open the folder containing the root `CMakeLists.txt`. On Windows use a WSL path such as `\\wsl.localhost\Ubuntu\home\developer\src\eq2emu`. Choose the Ubuntu WSL toolchain for the active CMake profile. Verify that configuration uses Linux CMake and C++ paths. Use a fresh build directory if switching from MinGW.
2. Create a Debug profile named `Debug-WSL` to match the tracked [.run configurations](.run/). Use `cmake-build-wsl-debug` for Unix Makefiles or the Linux Debug preset for Ninja. Supply any explicit dependency paths from the build guide. Enable `BUILD_TESTING` to run offline tests without server data.
3. For server debugging, first prepare an isolated runtime as described below. Select a WSL debugger such as GDB. Set breakpoints at `main` in `source/LoginServer/net.cpp` and `source/WorldServer/net.cpp`. Debug the shared `Login` configuration, then `WorldServer`. Both use `server/` as the working directory and build before launching. A breakpoint at entry verifies debugger attachment only.
4. With the same profile, run the offline test targets separately. The [startup assessment](tests/integration/startup.md) distinguishes the verified failure path from a full database-backed session. Interactive IDE debugging and client login still need verification on a configured workstation.

Discord chat bridging is disabled by default. To enable it, install DPP with its CMake package files and configure with `-DEQ2EMU_ENABLE_DISCORD=ON`.

### Linux installation script

Both Linux installers use the checkout containing the script. Check the
resolved locations without installing packages, cloning or writing files.

```bash
bash linux_compile_cmake.sh --print-paths
```

Running without that flag installs packages, builds both servers and
copies content and maps into the selected checkout's `server/` directory.
The legacy Make installer is `linux_compile.sh`. The CMake installer
accepts `CMAKE_BUILD_PARALLEL_LEVEL` to limit compiler jobs.

| Optional environment variable | Default |
| --- | --- |
| `EQ2_SOURCE_DIR` | Checkout containing the installer |
| `EQ2EMU_HOME_DIR` | Parent of the checkout |
| `EQ2EMU_FMT_SOURCE_DIR`, `EQ2EMU_RECAST_SOURCE_DIR` | `fmt`, `recastnavigation` under that parent |
| `EQ2_CONTENT_DIR`, `EQ2_MAPS_DIR` | `eq2emu-content`, `eq2emu-maps` under that parent |

Relative overrides start at the caller's working directory. When run
standalone outside a checkout, the installer uses the current directory
for dependencies and derives the clone name from `EQ2SOURCE_GIT` unless
`EQ2_SOURCE_DIR` is set. For direct CMake builds, pass dependency paths
as [CMake cache options](docs/build-dependencies.md).

### Moving or copying a checkout

CMake caches contain absolute paths. Keep generated build directories
out of copies. If already copied, preserve any needed binaries and logs,
then configure a clean build directory. With CMake 3.24 or newer,
`cmake --fresh --preset debug` regenerates a copied Debug cache. Repeat
for Release and reset the CMake cache for any copied CLion profiles.
Reapply any custom dependency options when configuring afresh. A running
server can continue using its existing binaries while you build in a
separate directory.

---

## 🗂️ Populating the Database

The server will not start until the game database is populated.

1. **Get the latest SQL dumps** for:
   - World database (`eq2emu.sql`)
   - Login database (`eq2emuls.sql`)

2. **Create two databases:**
   ```sql
   CREATE DATABASE eq2emu;
   CREATE DATABASE eq2ls;
   ```

3. **Import SQL data:**
   ```sql
   USE eq2emu;
   SOURCE LOCATIONOFSQL_UPDATES/eq2emu.sql;

   USE eq2ls;
   SOURCE LOCATIONOFSQL_UPDATES/eq2emuls.sql;
   ```

4. **Provision local database accounts.** Limit each account to the schema it needs. Login uses `eq2ls` for accounts and registered worlds. WorldServer uses `eq2emu` for content and persistent character state. Use private, distinct credentials. Keep the world registration secret separate from the database credentials.

---

## 🚀 Preparing for First Run

Work from an isolated development checkout’s `server/` directory. Preserve existing local files. Copy only missing examples and replace placeholders locally. Keep local configuration, logs, keys, database dumps and runtime data out of commits.

The [runtime layout](server/server_readme.md) lists XML definitions, maps and Lua folders. Use matching game content and schema versions. Supply `Maps/` and `Regions/` for navigation and region data, plus `ItemScripts/`, `PlayerScripts/`, `Quests/`, `RegionScripts/`, `SpawnScripts/`, `Spells/` and `ZoneScripts/` for world behavior. The server binaries alone do not include that content.

### 1️⃣ Create `login_db.ini` (from `login_db.ini.example`)

```ini
[Database]
host=localhost
user=<local-login-db-user>
password=<private-login-db-password>
database=eq2ls
```

### 2️⃣ Create `world_db.ini` (from `world_db.ini.example`)

```ini
[Database]
host=127.0.0.1
user=<local-world-db-user>
password=<private-world-db-password>
database=eq2emu
```

### 3️⃣ Create `server_config.json` (from `server_config.json.example`)

```json
{
  "LoginServer": {
    "loginserver": "127.0.0.1",
    "loginport": "9100",
    "worldname": "TestLabs",
    "worldaddress": "127.0.0.1",
    "worldport": "9001",
    "locked": "false",
    "account": "<world-account>",
    "password": "<private-world-secret>"
  },
  "WorldServer": {
    "Defaultstatus": "0",
    "webaddress": "",
    "webport": "",
    "webcertfile": "",
    "webkeyfile": "",
    "webhardcodeuser": "",
    "webhardcodepassword": ""
  },
  "LoginConfig": {
    "ServerMode": "StandAlone",
    "ServerPort": "9100",
    "ServerIP": "127.0.0.1",
    "AccountCreation": "0",
    "webloginaddress": "",
    "webloginport": "",
    "webcertfile": "",
    "webkeyfile": "",
    "webhardcodeuser": "",
    "webhardcodepassword": ""
  }
}
```

**Login and World endpoints**

- Login reads `LoginConfig.ServerIP` and `LoginConfig.ServerPort`. Point
  World at that Login endpoint with `LoginServer.loginserver` and
  `LoginServer.loginport` (here `127.0.0.1` and `9100`).
- Set `LoginServer.worldname` to the in-game server name (at least four
  characters) and `LoginServer.worldaddress` to the advertised World address.
  The example explicitly sets `LoginServer.worldport` to **9001**. If omitted,
  World keeps its [initial port of 9000](source/WorldServer/net.h#L47-L69).
- **account/password** – Server account credentials
- The optional web settings are separate. Leave `LoginConfig.webloginport`
  and `WorldServer.webport` blank when unused.

[World command-line options](source/WorldServer/net.cpp#L815-L856) apply
after JSON. Nonempty `--worldaddress` and `--webworldaddress` override
`LoginServer.worldaddress` and `WorldServer.webaddress` respectively.
Nonzero `--worldport` and `--webworldport` override the World client and
World web ports respectively. These options do not replace the required
Login endpoint or world name.

For an internal World address, pass `--internalworldaddress 127.0.0.1`
(loopback example). World ignores the legacy JSON field
`LoginServer.internalworldaddress`. Existing files can keep it without
migration.

### 4️⃣ Create `log_config.xml` (from `log_config.xml.example`)

### 5️⃣ Add Server to the Login Database

```sql
USE eq2ls;
INSERT INTO login_worldservers
SET note='',
    description='',
    name='$WORLD_NAME',
    account='$WORLD_ACCOUNT_NAME',
    password=SHA2('$WORLD_ACCOUNT_PASSWORD',512);
```

Replace the variables:
- `$WORLD_NAME` – Your chosen server name  
- `$WORLD_ACCOUNT_NAME` – `account` value from `server_config.json`  
- `$WORLD_ACCOUNT_PASSWORD` – `password` value from `server_config.json`

---

## ▶️ Running the Server

Use an isolated network. Advertised addresses alone do not guarantee listener isolation. With staged Release binaries, run Login first and confirm it bound the configured port. Then start WorldServer in another terminal and check that it registers. For Debug use `eq2world_debug`. Both working directories must contain the runtime files.

For a permitted local client, use a pre-provisioned test account and a supported client version. Point the login endpoint at `127.0.0.1:9100` in the same isolated network. Verify the listed world advertises a reachable address on port 9001 and that selecting it reaches character or zone loading. Check version mappings, registration and sanitized logs if the handoff fails.

```bash
# Terminal 1
./login
# Terminal 2, after Login is ready
./eq2world
```

Or using `screen`:

```bash
screen -d -m ./login
screen -d -m ./eq2world
```

---

## 🔄 Keeping Up-to-Date

To stay current:

1. Update source code:
   ```bash
   git pull
   ```

2. Rebuild and stage the binaries from the repository root.
   ```bash
   cmake --build --preset release
   cmake --install build/release --prefix "$PWD/server"
   ```

3. Apply the latest SQL updates.

Review database updates against the installed schema and test them on a disposable copy first. Avoid running unreviewed updater scripts.

---

## 🧩 Linux Troubleshooting

| Issue | Solution |
|-------|---------|
| `cc1plus: error: -Werror=class-memaccess` | Use GCC 8 or newer (`gcc -v` to check). |
| CMake cannot find `libmariadb` | Install the MariaDB development package (such as `libmariadb-dev`) and check `pkg-config --modversion libmariadb`. |
| CMake cannot find fmt or Recast Navigation | Install the corresponding CMake package or set the appropriate source-directory option above. |

---

## ✅ Summary

- **Compile** with CMake from CLion or the terminal
- **Populate** both `eq2emu` and `eq2ls` databases  
- **Configure** the `.ini` and `.json` files  
- **Run** `./login` and `./eq2world`  

Your EQ2Emu server should now be up and running on Linux.
