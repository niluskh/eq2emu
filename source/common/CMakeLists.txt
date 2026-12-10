add_library(eq2emu_build_settings INTERFACE)
target_compile_definitions(eq2emu_build_settings INTERFACE EQ2 _GNU_SOURCE)
target_compile_options(eq2emu_build_settings INTERFACE -Wall -pipe)
# Some common headers reach WorldServer headers even in the Login build.
target_include_directories(eq2emu_build_settings SYSTEM INTERFACE "${LUA_INCLUDE_DIR}")
target_link_options(eq2emu_build_settings INTERFACE -rdynamic)
target_link_libraries(eq2emu_build_settings INTERFACE
    PkgConfig::MariaDB Boost::boost OpenSSL::SSL OpenSSL::Crypto
    Threads::Threads ZLIB::ZLIB glm::glm fmt::fmt ${CMAKE_DL_LIBS} m
)
if(EQ2EMU_NATIVE_ARCH)
    target_compile_options(eq2emu_build_settings INTERFACE -march=native)
endif()

# Common sources inherit LOGIN or WORLD and the consuming server's compile options.
add_library(eq2emu_login_common INTERFACE)
target_link_libraries(eq2emu_login_common INTERFACE eq2emu_build_settings)
target_sources(eq2emu_login_common INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/CRC16.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Condition.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ConfigReader.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Crypto.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/DatabaseNew.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/DatabaseResult.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/EQEMuError.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/EQPacket.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/EQStream.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/EQStreamFactory.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/JsonParser.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Log.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/MiscFunctions.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Mutex.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/PacketStruct.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/RC4.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/TCPConnection.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Web/WebServer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/database.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dbcore.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/emu_opcodes.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/md5.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/misc.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/opcodemgr.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/packet_dump.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/packet_functions.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/timer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/unix.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/xmlParser.cpp
)

file(GLOB world_common_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/*/*.cpp"
)
add_library(eq2emu_world_common INTERFACE)
target_link_libraries(eq2emu_world_common INTERFACE eq2emu_build_settings)
target_sources(eq2emu_world_common INTERFACE ${world_common_sources})
