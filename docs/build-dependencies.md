# Building on Linux and Ubuntu WSL2

Run these steps in a Linux shell from a fresh repository root. On WSL2
use the Linux filesystem and Linux tools. No running database, database
dump, script pack or client is required to compile or run offline tests.

## Clean Ubuntu build

Install the build packages on a development machine you administer.
The package list matches the server dependencies in
[CI](../.github/workflows/static-analysis.yml). The workflow also installs
Clang-Tidy and matching resource headers.

```bash
sudo apt-get update
sudo apt-get install -y git g++ cmake ninja-build pkg-config \
  libmariadb-dev libboost-filesystem-dev libboost-iostreams-dev \
  libboost-program-options-dev libboost-regex-dev libfmt-dev \
  libssl-dev zlib1g-dev liblua5.4-dev libglm-dev
```

For reproducibility use the same Recast Navigation v1.6.0 revision as CI.
This is a one-time explicit checkout inside the ignored build tree.
The policy settings allow the older dependency on CMake 4 and keep
the graphical demo and dependency tests disabled on a fresh configure.

```bash
mkdir -p build
git clone --depth 1 --branch v1.6.0 https://github.com/recastnavigation/recastnavigation.git build/recastnavigation
test "$(git -C build/recastnavigation rev-parse HEAD)" = 6dc1667f580357e8a2154c28b7867bea7e8ad3a7 || exit 1
cmake --preset release -DEQ2EMU_NATIVE_ARCH=OFF \
  -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DCMAKE_POLICY_DEFAULT_CMP0077=NEW \
  -DEQ2EMU_RECAST_SOURCE_DIR="$PWD/build/recastnavigation"
cmake --build --preset release --target Login WorldServer -j3
```

Use `debug` for both preset names to create a separate Debug tree.
For tests, add the options in the [Catch2 setup](../tests/README.md)
to the same configure invocation. Keep the Recast options when using
that checkout. Lower parallelism on memory-constrained systems.

## How discovery works

The root project requests CMake 3.20 and C++17. Ninja is required for
the two [presets](../CMakePresets.json). GNU Make works in a separate
directory with the Unix Makefiles generator. The version column gives
observations from Ubuntu 26.04.1 WSL2, not new minimum requirements.

| Component | Purpose and discovery | Observed version |
| --- | --- | --- |
| GCC, CMake, Ninja | C++ compilation, configuration and build | 15.2.0, 4.2.3, 1.13.2 |
| pkg-config, MariaDB Connector/C | Locate libmariadb headers and client library for database access | 2.5.1, 3.4.9 |
| Boost | Headers plus filesystem, iostreams, program_options and regex for WorldServer. Minimum 1.69 | 1.90 |
| OpenSSL, zlib, Threads | TLS, compression and platform threading via CMake | 3.5.5, 1.3.1, system threads |
| Lua | Scripting and shared headers, exact 5.4 series | 5.4.8 |
| GLM, fmt | Geometry and formatting, CMake package configs | 1.0.1, 10.1.1 |
| Recast Navigation | Detour for WorldServer navigation | 1.6.0 pinned above |
| Catch2 | Test discovery and assertions only with BUILD_TESTING enabled | 3.8.1 private prefix |
| Python and Clang-Tidy | Optional [diagnostic reports](static-analysis.md) | Python 3.9+ required, LLVM 21.1.8 locally |
| DPP | Optional Discord bridge, dpp CMake config with EQ2EMU_ENABLE_DISCORD enabled | Disabled, untested |

[Dependency discovery](../cmake/Dependencies.cmake) checks installed
fmt and recastnavigation configs and otherwise tries sibling directories
`../fmt` and `../recastnavigation`. Avoid depending on those names by
setting `EQ2EMU_FMT_SOURCE_DIR` or `EQ2EMU_RECAST_SOURCE_DIR` to absolute
source paths. For installed packages outside the system search path use
`CMAKE_PREFIX_PATH`. Start with a fresh build directory when switching
providers. Check CMakeCache.txt for the selected paths and use
`pkg-config --modversion libmariadb` for the connector.

The separate linux_compile_cmake.sh installer uses a writable
EQ2EMU_HOME_DIR, installs packages and stages runtime content. Its
checkouts are independent of these pins. It is unnecessary for a build
check and can overwrite files under server/.

## Verification

- [Ubuntu 24.04 hosted run](https://github.com/niluskh/eq2emu/actions/runs/48954118714)
  at `dfaafe3` used GCC 13.3.0, CMake 3.31.6 and LLVM 18.1.3. Debug and
  Release each linked both servers and passed five CTest cases.
- On WSL2, a clean Ninja Debug build with testing disabled used installed
  configs. A separate tracked-only Release tree at `6feab09` used the
  pinned Recast source and system fmt. Both linked Login and WorldServer.
  The WSL Makefiles Debug and Ninja Release suites passed with the private
  Catch2 prefix. Packages were already available on WSL. No privileged
  installation, full server startup, Discord or interactive IDE run was
  part of these checks.
