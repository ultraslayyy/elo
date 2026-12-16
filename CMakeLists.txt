cmake_minimum_required(VERSION 3.20)

project(elo LANGUAGES C)

add_library(elo SHARED src/elo.c)

target_include_directories(elo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_compile_definitions(elo PRIVATE ELO_BUILD ELO_LIBRARY)

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
else()
    target_link_options(elo PRIVATE -static -static-libgcc)
endif()

add_executable(elo_test src/elo.c tests/test.c)

target_include_directories(elo_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

set_target_properties(elo elo_test PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)