cmake_minimum_required(VERSION 4.3.0)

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
add_compile_options(-Wno-unused-variable)

# --- pages: src/<name>/index.html -> di-st/<name>/index.html, src/index/ -> dist/ ---
# Each page gets the shared tags from src/head.html.
file(GLOB PAGE_HTML_FILES CONFIGURE_DEPENDS src/*/index.html)
set(PAGE_COPY_COMMANDS)
foreach(page_html ${PAGE_HTML_FILES})
    get_filename_component(page_dir "${page_html}" DIRECTORY)
    get_filename_component(page_name "${page_dir}" NAME)
    if(page_name STREQUAL "index")
        set(page_dest "${DIST_DIR}")
    else()
        set(page_dest "${DIST_DIR}/${page_name}")
    endif()
    list(APPEND PAGE_COPY_COMMANDS
        COMMAND ${CMAKE_COMMAND} -E make_directory "${page_dest}"
        COMMAND ${CMAKE_COMMAND}
            "-DHEAD=${CMAKE_CURRENT_SOURCE_DIR}/src/head.html"
            "-DINPUT=${page_html}"
            "-DOUTPUT=${page_dest}/index.html"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/inject_head.cmake"
    )
endforeach()

# --- dist/: static/ + pages + clay.js + index.wasm ---
# Only runs after index.wasm built successfully, so a broken build leaves the last good dist/ alone.
add_custom_target(dist ALL
    COMMAND ${CMAKE_COMMAND} -E rm -rf "${DIST_DIR}"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/static" "${DIST_DIR}"
    ${PAGE_COPY_COMMANDS}
    COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/src/clay.js" "$<TARGET_FILE:index>" "${DIST_DIR}"
    DEPENDS index
    COMMENT "Assembling dist/"
    VERBATIM
)
