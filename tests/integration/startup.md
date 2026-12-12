# Isolated startup assessment

**Decision for #24** — Keep full startup out of ordinary CTest. The
checkout contains packet definitions and examples but no populated SQL
fixtures. Before enabling a separate integration job, supply compatible,
redistributable login and world snapshots, a synthetic registered world,
matching scripts and maps, and an isolated MariaDB service. Pin the fixture
versions alongside the server revision. Empty tables cannot verify opcode
loading, registration or gameplay data.

## Checked failure path

Both WSL Debug executables reached database initialization and exited 1
with connection error 2002 and a database initialization failure. This
confirms failure reporting only. No real database, credentials or runtime
directory were used. To repeat on Linux with user namespaces enabled,
build the Debug preset and run the following from the checkout root.

```bash
unshare -Urn bash -eu <<'ISOLATED'
ip link set lo up
test "$(ip -o link show | cut -d: -f2 | tr -d ' ')" = lo
ulimit -c 0
python3 - <<'PY'
from pathlib import Path
import json, shutil, subprocess, tempfile

with tempfile.TemporaryDirectory(dir="build") as tmp:
    root = Path(tmp)
    shutil.copyfile("server/log_config.xml.example", root / "log_config.xml")
    config = {"loginconfig": {"serverip": "127.0.0.1", "serverport": "19100",
                              "accountcreation": "0"}}
    (root / "server_config.json").write_text(json.dumps(config))
    for db, exe in [("login", "login"), ("world", "eq2world_debug")]:
        (root / (db + "_db.ini")).write_text(
            "[Database]\nhost=127.0.0.1\nuser=fixture\npassword=fixture\ndatabase=fixture\n")
        result = subprocess.run([Path("build/debug", exe).absolute()], cwd=root,
                                stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, timeout=15)
        if result.returncode != 1 or b"2002" not in result.stdout:
            raise SystemExit(f"{exe} did not report the expected DB failure")
        print(exe, "reported the expected unavailable database")
PY
ISOLATED
```

If namespace isolation fails, stop. Never fall back to the host network.

## Proposed positive fixture

1. Start with an empty temporary working directory and loopback-only
   network namespace. Start a disposable MariaDB instance inside it on
   127.0.0.1:3306 with a private socket and data directory. Import
   eq2emuls.sql and eq2emu.sql into distinct schemas with test-only users.
   Register the synthetic world in the login schema per the README.
2. Generate login_db.ini, world_db.ini, server_config.json and log_config.xml
   from the tracked examples. Set all addresses to 127.0.0.1, match the
   login and world connection settings, use ports 9100 and 9001 and disable
   web, peer and external integrations. Stage CommonStructs.xml and
   LoginStructs.xml for Login, plus WorldStructs.xml, SpawnStructs.xml and
   ItemStructs.xml for WorldServer. Supply the matching ItemScripts, Quests,
   RegionScripts, SpawnScripts, Spells, ZoneScripts, PlayerScripts, Maps and
   Regions directories listed in linux_compile_cmake.sh.
3. Allow 60 seconds for Login. Verify its bound socket and continued
   process health. The listening message in source/LoginServer/net.cpp
   precedes eqsf.Open and cannot establish readiness alone. Allow 180
   seconds for WorldServer to finish data loading and bind its port.
   Check the successful open branch in source/WorldServer/net.cpp,
   registration on Login and 10 seconds of stable operation.
4. Fail on early exit, bind failure, missing fixtures, initialization
   errors or timeout. Retain sanitized stage, elapsed time, exit status
   and relevant log lines only. Always stop the test world then login
   with SIGINT, wait up to 10 seconds and terminate only remaining child
   processes. Stop the disposable database and discard its namespace,
   temporary files and data directory even on failure.
