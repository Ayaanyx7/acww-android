cmake_minimum_required(VERSION 3.22.1)
project(acww_android LANGUAGES C CXX ASM)

get_filename_component(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../.." ABSOLUTE)
add_subdirectory("${REPO_ROOT}/android/app/jni/SDL" "${CMAKE_BINARY_DIR}/SDL2")

set(DS_GAME_FLAGS
    -fPIC -fno-short-enums -fsigned-char -fshort-wchar
    -ffreestanding -nostdinc -fno-strict-aliasing -fno-builtin
    -ffp-contract=off -O1 -g -w -fno-omit-frame-pointer -falign-functions=4
    -DMODERN -DHOST -DGAME_VERSION_USA
    "-I${REPO_ROOT}/include"
    -include "${REPO_ROOT}/include/host_libc_rename.h"
)

set(DS_CXX_ONLY
    -std=gnu++14 -fno-exceptions -fno-rtti -fno-threadsafe-statics
    -fno-use-cxa-atexit -fno-sized-deallocation -fstandalone-debug
)

file(GLOB_RECURSE SRC_C "${REPO_ROOT}/src/*.c")
file(GLOB_RECURSE SRC_CXX "${REPO_ROOT}/src/*.cpp")
file(GLOB_RECURSE DS_C "${REPO_ROOT}/modern/ds/*.c")

set(GAME_UNITS ${SRC_C} ${SRC_CXX} ${DS_C}
    "${REPO_ROOT}/modern/gen/shared_calls.c"
    "${REPO_ROOT}/modern/gen/shared_table.c"
)

# Apply -funsigned-char to any src/ file with // mwcc-flags: -char unsigned
foreach(f ${SRC_C} ${SRC_CXX})
    file(READ "${f}" HEAD LIMIT 512)
    if(HEAD MATCHES "mwcc-flags:[^\n]*-char[ \t]+unsigned")
        set_source_files_properties("${f}" PROPERTIES COMPILE_OPTIONS "-funsigned-char")
    endif()
endforeach()

add_library(game_begin OBJECT "${REPO_ROOT}/modern/link/game_begin.c")
target_compile_options(game_begin PRIVATE ${DS_GAME_FLAGS} -std=gnu11)

add_library(game_core OBJECT ${GAME_UNITS})
target_compile_options(game_core PRIVATE
    ${DS_GAME_FLAGS}
    $<$<COMPILE_LANGUAGE:C>:-std=gnu11>
    $<$<COMPILE_LANGUAGE:CXX>:${DS_CXX_ONLY}>
)

add_library(game_end OBJECT "${REPO_ROOT}/modern/link/game_end.c")
target_compile_options(game_end PRIVATE ${DS_GAME_FLAGS} -std=gnu11)

file(GLOB_RECURSE HOST_UNITS
    "${REPO_ROOT}/modern/host/*.c"
    "${REPO_ROOT}/modern/host/*.cpp"
    "${REPO_ROOT}/modern/host/*.S"
)
list(FILTER HOST_UNITS EXCLUDE REGEX ".*/(viewer|tests)/.*")
list(FILTER HOST_UNITS EXCLUDE REGEX ".*/(melon|melon_platform)\\.(c|cpp)$")

list(APPEND HOST_UNITS
    "${REPO_ROOT}/modern/gen/gaps.c"
    "${REPO_ROOT}/modern/gen/overlay_table.c"
)

set_source_files_properties("${REPO_ROOT}/modern/host/main.c" PROPERTIES COMPILE_DEFINITIONS "main=acww_main")

add_library(main SHARED
    android_main.cpp
    $<TARGET_OBJECTS:game_begin>
    $<TARGET_OBJECTS:game_core>
    $<TARGET_OBJECTS:game_end>
    ${HOST_UNITS}
)

target_include_directories(main PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${REPO_ROOT}/include" "${REPO_ROOT}/modern/host")
target_compile_definitions(main PRIVATE HOST HOST_FRONTEND_SDL=1)
target_compile_options(main PRIVATE -fPIC -O1 -g -ffp-contract=off -fno-omit-frame-pointer)
target_link_options(main PRIVATE -Wl,--no-fatal-warnings)
target_link_libraries(main PRIVATE SDL2 SDL2main android log GLESv2)
