file(GLOB world_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/*/*.cpp"
)
add_executable(WorldServer ${world_sources})
set_target_properties(WorldServer PROPERTIES OUTPUT_NAME eq2world OUTPUT_NAME_DEBUG eq2world_debug)
target_compile_definitions(WorldServer PRIVATE WORLD $<$<CONFIG:Debug>:DEBUG>)
target_compile_options(WorldServer PRIVATE
    -Wno-reorder $<$<CONFIG:Debug>:-O> $<$<CONFIG:Release>:-O2>
)
target_link_libraries(WorldServer PRIVATE
    eq2emu_world_common Boost::filesystem Boost::iostreams Boost::program_options Boost::regex
    RecastNavigation::Detour Lua::Lua
)
if(EQ2EMU_ENABLE_DISCORD)
    find_package(dpp CONFIG REQUIRED)
    target_compile_definitions(WorldServer PRIVATE DISCORD)
    target_link_libraries(WorldServer PRIVATE dpp::dpp)
endif()
