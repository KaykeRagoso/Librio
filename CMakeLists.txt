cmake_minimum_required(VERSION 3.16)

project(Librio VERSION 0.1.0 LANGUAGES C)

include(CTest)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(raylib CONFIG QUIET)

if(TARGET raylib)
    set(RAYLIB_TARGET raylib)
elseif(TARGET raylib::raylib)
    set(RAYLIB_TARGET raylib::raylib)
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(RAYLIB REQUIRED IMPORTED_TARGET raylib)
    set(RAYLIB_TARGET PkgConfig::RAYLIB)
endif()

add_executable(librio
    src/animation.c
    src/audio.c
    src/camera.c
    src/collision.c
    src/enemy.c
    src/game.c
    src/level.c
    src/main.c
    src/player.c
    src/ui.c
)

target_include_directories(librio PRIVATE include)
target_link_libraries(librio PRIVATE ${RAYLIB_TARGET})
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/assets/levels")
foreach(level IN ITEMS world1-1 world1-2 world1-3)
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/levels/${level}.txt"
        "${CMAKE_BINARY_DIR}/assets/levels/${level}.txt"
        COPYONLY
    )
endforeach()

if(BUILD_TESTING)
    add_executable(librio_level_tests
        tests/level_test.c
        src/collision.c
        src/level.c
    )
    target_include_directories(librio_level_tests PRIVATE include)
    target_link_libraries(librio_level_tests PRIVATE ${RAYLIB_TARGET})
    add_test(NAME librio_level_tests COMMAND librio_level_tests)
endif()

if(MSVC)
    target_compile_options(librio PRIVATE /W4)
else()
    target_compile_options(librio PRIVATE -Wall -Wextra -Wpedantic)
endif()

install(TARGETS librio
    RUNTIME DESTINATION "."
)
install(DIRECTORY assets/levels/
    DESTINATION "assets/levels"
)

set(CPACK_GENERATOR ZIP)
set(CPACK_PACKAGE_NAME "Librio")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_FILE_NAME
    "Librio-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}"
)
include(CPack)
