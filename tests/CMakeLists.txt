find_package(Catch2 3 CONFIG REQUIRED)
include(Catch)

add_executable(eq2emu_tests
    unit/fixed_field.cpp
    unit/mob_coins.cpp
    unit/coin_purse.cpp
    unit/encounter_end.cpp
    unit/timer.cpp
    unit/race_labels.cpp
    unit/loot_scaling.cpp
    ../source/WorldServer/RaceTypes/RaceTypes.cpp
    characterization/movement.cpp
    ../source/WorldServer/Zone/position.cpp
    ../source/common/string_util.cpp
    ../source/common/timer.cpp
)
target_include_directories(eq2emu_tests PRIVATE ../source/common ../source/WorldServer)
target_link_libraries(eq2emu_tests PRIVATE Catch2::Catch2WithMain glm::glm)
catch_discover_tests(eq2emu_tests)

# Exercise the login payload writer without linking either server entry point.
add_executable(packet_tests
    characterization/login_packet.cpp
    unit/login_listener.cpp
    ../source/common/ConfigReader.cpp
    ../source/common/PacketStruct.cpp
    ../source/common/xmlParser.cpp
    ../source/common/MiscFunctions.cpp
    ../source/common/Mutex.cpp
    ../source/common/unix.cpp
    ../source/common/Log.cpp
    ../source/common/opcodemgr.cpp
    ../source/common/emu_opcodes.cpp
)
target_include_directories(packet_tests PRIVATE ../source/common ${LUA_INCLUDE_DIR})
target_compile_definitions(packet_tests PRIVATE LOGIN EQ2 FX INVERSEXY
    LOGIN_STRUCTS="${PROJECT_SOURCE_DIR}/server/LoginStructs.xml")
# Keep only the server variants of shared sources in the analysis database.
set_target_properties(eq2emu_tests packet_tests PROPERTIES EXPORT_COMPILE_COMMANDS OFF)
# Drop unrelated server functions from the shared implementation files.
target_compile_options(packet_tests PRIVATE -ffunction-sections -fdata-sections)
target_link_options(packet_tests PRIVATE -Wl,--gc-sections)
target_link_libraries(packet_tests PRIVATE Catch2::Catch2WithMain Threads::Threads fmt::fmt PkgConfig::MariaDB OpenSSL::Crypto)
catch_discover_tests(packet_tests)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_test(NAME installer_paths COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/installer_paths.sh")
endif()
