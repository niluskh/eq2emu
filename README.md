# EQ2Emu – Linux Installation & Setup Guide

This guide walks you through compiling, installing, and running an **EverQuest II Emulator** server on Linux.

---

## 🛠️ Pre-Requisites

- **MariaDB Server** (MySQL is **not supported**)
- GCC 8 or newer (required for compilation)
- CMake 3.20 or newer and Ninja or GNU Make

> Ensure MariaDB is installed and running before continuing.

---

## ⚙️ Compilation & Installation

### Terminal

Install the C++ development dependencies on Debian or Ubuntu.

```bash
sudo apt install g++ cmake ninja-build pkg-config libmariadb-dev libboost-all-dev \
  libssl-dev zlib1g-dev liblua5.4-dev libglm-dev
```

Run the Release preset from the repository root. CMake searches for installed fmt and Recast Navigation packages and falls back to checkouts named `fmt` and `recastnavigation` next to this repository.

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

Open the repository root as a CMake project and enable the Linux Debug or Linux Release profile. If CLion already has the old Makefile project linked, load the root `CMakeLists.txt` as a CMake project. Select `Login` or `WorldServer` from the shared run configurations. Both use `server/` as their working directory to find the runtime files. Select Linux Debug when setting breakpoints or stepping through code.

Discord chat bridging is disabled by default. To enable it, install DPP with its CMake package files and configure with `-DEQ2EMU_ENABLE_DISCORD=ON`.

### Linux installation script

Run `bash linux_compile_cmake.sh` from the checkout to install build dependencies, build both servers, and copy content and maps into `server/`. The script stores dependency and content checkouts in `EQ2EMU_HOME_DIR` (default `/home/eq2emu`). Set it to a writable directory if needed. Set `CMAKE_BUILD_PARALLEL_LEVEL` to limit parallel compiler jobs. The Makefiles and `linux_compile.sh` are available for legacy builds.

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

4. **Create a dedicated user:**
   ```sql
   CREATE USER 'eq2emu'@localhost IDENTIFIED BY 'eq2emu';
   GRANT ALL PRIVILEGES ON *.* TO 'eq2emu'@localhost IDENTIFIED BY 'eq2emu';
   ```

---

## 🚀 Preparing for First Run

Work from the checkout’s `server/` directory.

### 1️⃣ Create `login_db.ini` (from `login_db.ini.example`)

```ini
[Database]
host=localhost
user=eq2emu         # your DB user
password=eq2emu     # your DB password
database=eq2ls
```

### 2️⃣ Create `world_db.ini` (from `world_db.ini.example`)

```ini
[Database]
host=127.0.0.1
user=eq2emu         # your DB user
password=eq2emu     # your DB password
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
    "internalworldaddress": "127.0.0.1",
    "worldport": "9001",
    "locked": "false",
    "account": "testlabs",
    "password": "testpass"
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
    "AccountCreation": "1",
    "webloginaddress": "",
    "webloginport": "",
    "webcertfile": "",
    "webkeyfile": "",
    "webhardcodeuser": "",
    "webhardcodepassword": ""
  }
}
```

Replace:
- **loginserver** – IP of login server (e.g. `127.0.0.1`)
- **worldname** – Your in-game server name
- **worldaddress/internalworldaddress** – IP of world server
- **account/password** – Server account credentials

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

Both executables must run:

```bash
./login &
./eq2world &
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

**Optional automation script:**
```bash
wget -cO - https://www.dropbox.com/s/32qqmmviblulhwl/updater.sh?dl=1 > updater.sh
chmod +x updater.sh
./updater.sh
```

Then apply new SQL files found in `SQL_UPDATES`.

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
