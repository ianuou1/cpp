cmake_minimum_required(VERSION 3.16)
project(CppChatRoom LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(chat_common
    src/common/protocol.cpp
    src/common/util.cpp
    src/common/net.cpp
)
target_include_directories(chat_common PUBLIC include)

if(WIN32)
    target_link_libraries(chat_common PUBLIC ws2_32)
endif()

add_executable(chat_server
    src/server/main.cpp
    src/server/server.cpp
    src/server/storage.cpp
)
target_link_libraries(chat_server PRIVATE chat_common)

add_executable(chat_client
    src/client/main.cpp
    src/client/client.cpp
)
target_link_libraries(chat_client PRIVATE chat_common)

if(MSVC)
    add_compile_options(/utf-8)
    target_compile_options(chat_common PRIVATE /W4)
    target_compile_options(chat_server PRIVATE /W4)
    target_compile_options(chat_client PRIVATE /W4)
else()
    target_compile_options(chat_common PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(chat_server PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(chat_client PRIVATE -Wall -Wextra -Wpedantic)
    find_package(Threads REQUIRED)
    target_link_libraries(chat_server PRIVATE Threads::Threads)
    target_link_libraries(chat_client PRIVATE Threads::Threads)
endif()

# Optional self-tests. They exercise protocol, validation and persistent storage.
include(CTest)
if(BUILD_TESTING)
    add_executable(chatroom_tests tests/chatroom_tests.cpp)
    target_link_libraries(chatroom_tests PRIVATE chat_common)
    target_sources(chatroom_tests PRIVATE src/server/storage.cpp)
    if(NOT MSVC)
        target_compile_options(chatroom_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME chatroom_tests COMMAND chatroom_tests)
endif()
