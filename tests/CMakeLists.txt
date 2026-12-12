find_package(Catch2 3 CONFIG REQUIRED)
include(Catch)

add_executable(eq2emu_tests
    unit/timer.cpp
    characterization/movement.cpp
    ../source/WorldServer/Zone/position.cpp
    ../source/common/string_util.cpp
    ../source/common/timer.cpp
)
target_include_directories(eq2emu_tests PRIVATE ../source/common ../source/WorldServer)
target_link_libraries(eq2emu_tests PRIVATE Catch2::Catch2WithMain glm::glm)
catch_discover_tests(eq2emu_tests)
