cmake_minimum_required(VERSION 3.16)
project(SearchX CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

include_directories(${PROJECT_SOURCE_DIR}/include)

find_package(Threads REQUIRED)

# Core engine sources, shared by both the console app and the REST API.
set(CORE_SOURCES
    src/DocumentReader.cpp
    src/Tokenizer.cpp
    src/InvertedIndex.cpp
    src/Trie.cpp
    src/FuzzyMatcher.cpp
    src/SearchEngine.cpp
)

# Console app: interactive search in the terminal.
add_executable(searchx
    src/main.cpp
    ${CORE_SOURCES}
)
target_link_libraries(searchx PRIVATE Threads::Threads)

# REST API: same engine, exposed over HTTP via raw POSIX sockets.
add_executable(searchx_api
    src/api_main.cpp
    src/HttpServer.cpp
    ${CORE_SOURCES}
)
target_link_libraries(searchx_api PRIVATE Threads::Threads)
