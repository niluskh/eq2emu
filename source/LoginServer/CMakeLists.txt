add_executable(Login
    LWorld.cpp
    LoginAccount.cpp
    LoginDatabase.cpp
    PacketHeaders.cpp
    Web/LoginWeb.cpp
    client.cpp
    net.cpp
)
set_target_properties(Login PROPERTIES OUTPUT_NAME login)
target_compile_definitions(Login PRIVATE LOGIN FX INVERSEXY)
target_compile_options(Login PRIVATE
    -O0 -ggdb -UNDEBUG
    -Wuninitialized -Wwrite-strings -Wcast-qual -Wcomment -Wcast-align -Wno-deprecated
)
target_link_libraries(Login PRIVATE eq2emu_login_common)
