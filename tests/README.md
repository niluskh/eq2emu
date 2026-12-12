# Offline tests

The default build leaves `BUILD_TESTING` off. It does not look for Catch2
or download anything. For tests, install a Catch2 **3.x** development
package with its CMake config and Catch.cmake. On systems with only v2,
or without a system package, prepare the pinned v3.8.1 release explicitly
from the repository root. This prefix belongs to this checkout only.

```bash
mkdir -p build
git clone --branch v3.8.1 --depth 1 https://github.com/catchorg/Catch2.git build/catch-src
test "$(git -C build/catch-src rev-parse HEAD)" = 2b60af89e23d28eefc081bc930831ee9d45ea58b || exit 1
cmake -S build/catch-src -B build/catch-build -G Ninja -DBUILD_TESTING=OFF \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PWD/build/catch"
cmake --build build/catch-build -j3
cmake --install build/catch-build
```

Use the usual server build prerequisites. Omit CMAKE_PREFIX_PATH when
using an installed package. Choose a separate build directory for each
generator and configuration.

```bash
cmake --preset debug -DBUILD_TESTING=ON -DCMAKE_PREFIX_PATH="$PWD/build/catch"
cmake --build --preset debug --target eq2emu_tests packet_tests
ctest --test-dir build/debug --output-on-failure --no-tests=error
build/debug/eq2emu_tests '[timer]'
```

For Release, substitute `release` for `debug`. In CLion, choose the Ubuntu
WSL toolchain and add `-DBUILD_TESTING=ON` to the Debug CMake profile.
For a private prefix, also add `-DCMAKE_PREFIX_PATH=/absolute/linux/path/to/build/catch`.
Reload CMake, build `eq2emu_tests` and `packet_tests` and run the target or individual cases
from the test gutter. The equivalent terminal profile uses
`-S . -B cmake-build-wsl-debug -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Debug`
instead of the preset. Use the same build directory for CTest.

Place small isolated tests in `unit/` and behavior snapshots in
`characterization/`. Reserve `integration/` for separately enabled
fixtures with explicit setup and teardown. Keep the default suite offline.
Timer tests leave the application clock fixed. They require no sleeps,
runtime configuration, game content or database.

## Login payload coverage

`packet_tests` loads the tracked `server/LoginStructs.xml` and requests
the exact `LS_CreateCharacterReply` layouts 1 and 1189. The byte fixtures
follow the field order and sizes in the first two definitions. Compare
the assignments in `source/LoginServer/client.cpp`. The four-byte unknown
field moves the response from offset 4 to 8. The name starts at 7 or 11
after its two-byte length. Inputs are synthetic. The fixture covers
little-endian payloads only. It does not test opcode negotiation, other
versions, transport or client behavior.
