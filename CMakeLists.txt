cmake_minimum_required(VERSION 3.20)
project(atg1 C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# 1. Fetch SDL3 automatically via Direct Archive Download (No Git required)
# ---------------------------------------------------------------------------
include(FetchContent)

# Pinned release tarball + hash so configures are reproducible. To upgrade, take
# the SDL3-<ver>.tar.gz asset and its sha256 digest from the GitHub release page.
FetchContent_Declare(
    SDL3
    URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.20/SDL3-3.4.20.tar.gz
    URL_HASH SHA256=f3bb06f55bed9557227a700af2ea62e49497ebdf58037732a731a5fb3ef8581f
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)


# Current SDL defaults to the shared library only. These have to be set
# before FetchContent adds SDL, or SDL3::SDL3-static is never created.
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
# Our adapter tests use SDL itself, not SDL's optional test-harness library.
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(SDL3)

# ---------------------------------------------------------------------------
# 2. Game Core Sources (Shared logic files)
# ---------------------------------------------------------------------------
file(GLOB GAME_CORE_SOURCES CONFIGURE_DEPENDS
    "src/game/*.c"
    "src/game/*.cpp"
)

# ---------------------------------------------------------------------------
# 3. Modern SDL3 Executable Target
# ---------------------------------------------------------------------------
set(SDL_PORT_SOURCES
    src/sdl/main.c
    src/sdl/smk.c
    src/sdl/intro_movie.c
    src/sdl/game_bridge.c
    src/sdl/gameplay_bridge.c
    src/sdl/pause_map.c
    src/sdl/stubs.c
    src/sdl/net_bridge.c
    src/sdl/mgl_video.c
    src/sdl/ail_stubs.c
    src/sdl/pcm_stream.c
    src/sdl/redbook_bridge.c
    src/sdl/frame_pace.c
    src/sdl/hw_render.c
    src/sdl/player_a.c
    src/sdl/settings.c
    src/sdl/campaign.c
    src/sdl/campaign_driveby.c
    src/sdl/campaign_music.c
    src/sdl/campaign_script.c
    src/sdl/campaign_game.c
    src/sdl/campaign_cutscene.c
    src/sdl/gamepad.c
    src/sdl/atg_menu.c
    src/sdl/game_mode.c

    # Explicit Platform Audio Sources
    src/game/platform/audio.c
    src/game/platform/cdaudio.c

    ${GAME_CORE_SOURCES}
)

add_executable(atg1_sdl ${SDL_PORT_SOURCES})

# Include headers for both game and sdl directories
target_include_directories(atg1_sdl PRIVATE
    src
    src/game
    src/sdl
)

# Link against the fetched SDL3 target
target_link_libraries(atg1_sdl PRIVATE SDL3::SDL3-static)

if(WIN32)
    target_link_libraries(atg1_sdl PRIVATE ws2_32)
endif()

target_compile_definitions(atg1_sdl PRIVATE
    ATG_ENHANCEMENTS=1
    ATG_FIXES=1
)

# Remap fopen in the retail sources only. The matching build does not use
# this target, so those objects stay on the 1997 path literals.
set(ATG_FOPEN_SHIM_SOURCES
    ${GAME_CORE_SOURCES}
    src/game/platform/audio.c
    src/game/platform/cdaudio.c
)
if(MSVC)
    set_source_files_properties(${ATG_FOPEN_SHIM_SOURCES} PROPERTIES
        COMPILE_OPTIONS "/FIcampaign_fopen.h")
else()
    set_source_files_properties(${ATG_FOPEN_SHIM_SOURCES} PROPERTIES
        COMPILE_OPTIONS "-include;campaign_fopen.h")
endif()

if(MSVC)
    # Port/compat defines. ASan and CRT debug mapping stay Debug-only so
    # Release can run outside Visual Studio without clang_rt.asan_*.dll.
    target_compile_definitions(atg1_sdl PRIVATE
        _CRT_SECURE_NO_WARNINGS
        _CRT_NONSTDC_NO_WARNINGS
        $<$<CONFIG:Debug>:_CRTDBG_MAP_ALLOC>
    )

    # --- Debug: AddressSanitizer (VS debugger PATH supplies the runtime DLL)
    target_compile_options(atg1_sdl PRIVATE $<$<CONFIG:Debug>:/fsanitize=address>)
    target_link_options(atg1_sdl PRIVATE $<$<CONFIG:Debug>:/fsanitize=address>)
    set_property(TARGET atg1_sdl PROPERTY
        VS_DEBUGGER_ENVIRONMENT "$<$<CONFIG:Debug>:ASAN_OPTIONS=redzone=64:detect_stack_use_after_return=1:strict_init_order=1>"
    )

    # --- Shared warnings
    target_compile_options(atg1_sdl PRIVATE
        /W4          # Level 4 warnings
        /sdl         # Enable additional security checks

        # Explicitly turn on strict truncation & sign mismatch warnings:
        /w14244      # Conversion from 'type1' to 'type2' (possible loss of data, e.g. int32 to int16/int8)
        /w14267      # Conversion from 'size_t' to 'type' (possible loss of data)
        /w14305      # Truncation from 'type1' to 'type2' (e.g. double to float or larger to smaller)
        /w14018      # Signed/unsigned mismatch in comparison ('<', '>', '<=', '>=')
        /w14388      # Signed/unsigned mismatch in extended comparisons

        # Uninitialized variable warnings
        /w14701      # Potentially uninitialized local variable used
        /w14703      # Potentially uninitialized local pointer variable used

        /we4013

        $<$<CONFIG:Debug>:/analyze>  # Native analysis is slow; keep it off Release
    )

    # --- Release/RelWithDebInfo: optimized, no sanitizer, PDB for crash dumps
    # /O2 /DNDEBUG /MD already come from CMAKE_<LANG>_FLAGS_RELEASE.
    set(ATG_OPT_CONFIG "$<CONFIG:Release,RelWithDebInfo>")
    target_compile_options(atg1_sdl PRIVATE
        $<${ATG_OPT_CONFIG}:/Oi>   # Intrinsics
        $<${ATG_OPT_CONFIG}:/Gy>   # Function-level linking
        $<${ATG_OPT_CONFIG}:/Gw>   # COMDAT folding of globals
        $<${ATG_OPT_CONFIG}:/GL>   # Whole-program optimization
        $<${ATG_OPT_CONFIG}:/Zi>   # PDB (does not change codegen)
    )
    target_link_options(atg1_sdl PRIVATE
        $<${ATG_OPT_CONFIG}:/LTCG>
        $<${ATG_OPT_CONFIG}:/OPT:REF>
        $<${ATG_OPT_CONFIG}:/OPT:ICF>
        $<${ATG_OPT_CONFIG}:/INCREMENTAL:NO>
        $<${ATG_OPT_CONFIG}:/DEBUG:FULL>
    )

else()
    # GCC/Clang. The reconstructed sources type-pun through casts such as
    # *(int*)((char*)&x), so strict-aliasing optimizations must stay off.
    target_compile_options(atg1_sdl PRIVATE
        -fno-strict-aliasing
        -Wall
        -Wextra
        -Werror=implicit-function-declaration   # matches MSVC /we4013
    )
endif()

# CTest supplies the standard BUILD_TESTING option. The Visual Studio Release
# configurations disable it; command-line builds can choose it independently.
include(CTest)
if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/sdl/CMakeLists.txt")
    add_subdirectory(tests/sdl)
endif()
