cmake_minimum_required(VERSION 3.27)

# Build with emscripten (for its libc), found via emcc on PATH.
if(NOT CMAKE_TOOLCHAIN_FILE)
    find_program(EMCC emcc REQUIRED)
    get_filename_component(EMSCRIPTEN_ROOT "${EMCC}" DIRECTORY)
    set(CMAKE_TOOLCHAIN_FILE "${EMSCRIPTEN_ROOT}/cmake/Modules/Platform/Emscripten.cmake")
endif()

project(website C)
set(CMAKE_C_STANDARD 99)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(DIST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/dist")

# --- index.wasm ---
file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS src/*.c src/*.h include/*.c include/*.h)

add_executable(index ${PROJECT_SOURCES})
set_target_properties(index PROPERTIES SUFFIX ".wasm")
target_include_directories(index PRIVATE include)
target_include_directories(index SYSTEM PRIVATE clay)
target_compile_definitions(index PRIVATE CLAY_WASM)
target_compile_options(index PRIVATE -Os -Wall)
# A plain .wasm with no emscripten JS glue: index.html loads it directly.
target_link_options(index PRIVATE
    -sSTANDALONE_WASM
    --no-entry
    -sALLOW_MEMORY_GROWTH
)

# --- dist/: static/ + index.html + index.wasm ---
# Only runs after index.wasm built successfully, so a broken build leaves the last good dist/ alone.
add_custom_target(dist ALL
    COMMAND ${CMAKE_COMMAND} -E rm -rf "${DIST_DIR}"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/static" "${DIST_DIR}"
    COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/src/index.html" "$<TARGET_FILE:index>" "${DIST_DIR}"
    DEPENDS index
    COMMENT "Assembling dist/"
    VERBATIM
)
