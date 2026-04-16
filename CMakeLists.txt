cmake_minimum_required(VERSION 3.10)
project(Asteroids VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL2 REQUIRED)

# Use pkg-config for SDL2_ttf to ensure proper linking
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2_TTF REQUIRED SDL2_ttf)

# Try to find SDL2_mixer using pkg-config
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(SDL2_MIXER QUIET sdl2-mixer)
endif()

# Also check for SDL_mixer as fallback
if(NOT SDL2_MIXER_FOUND)
    find_library(SDL2MIXER_LIBRARY SDL2_mixer)
    if(SDL2MIXER_LIBRARY)
        set(SDL2_MIXER_FOUND TRUE)
        set(SDL2_MIXER_LIBRARIES ${SDL2MIXER_LIBRARY})
    endif()
endif()

set(ENABLE_AUDIO OFF)
if(SDL2_MIXER_FOUND)
    set(ENABLE_AUDIO ON)
    message(STATUS "Audio enabled - SDL2_mixer found")
else()
    message(STATUS "Audio disabled - SDL2_mixer not found")
endif()

add_executable(asteroids 
    src/main.cpp
    src/game.cpp
    src/game.hpp
    src/entities.cpp
    src/entities.hpp
    src/renderer.cpp
    src/renderer.hpp
)

if(ENABLE_AUDIO)
    target_sources(asteroids PRIVATE src/audio.cpp src/audio.hpp)
    if(SDL2_MIXER_INCLUDE_DIRS)
        target_include_directories(asteroids PRIVATE ${SDL2_MIXER_INCLUDE_DIRS})
    else()
        target_include_directories(asteroids PRIVATE ${SDL2_INCLUDE_DIRS})
    endif()
    target_link_libraries(asteroids ${SDL2_MIXER_LIBRARIES})
    target_compile_definitions(asteroids PRIVATE ENABLE_AUDIO=1)
else()
    target_compile_definitions(asteroids PRIVATE ENABLE_AUDIO=0)
endif()

target_include_directories(asteroids PRIVATE ${SDL2_INCLUDE_DIRS} ${SDL2_TTF_INCLUDE_DIRS} ${CMAKE_SOURCE_DIR})
target_link_libraries(asteroids ${SDL2_LIBRARIES} ${SDL2_TTF_LIBRARIES})

# Unit tests
add_executable(test_audio tests/test_audio.cpp)
add_executable(test_audio_integration tests/test_audio_integration.cpp)
add_executable(test_entity tests/test_entity.cpp)
add_executable(test_audio_benchmark tests/test_audio_benchmark.cpp)
add_executable(test_boss tests/test_boss.cpp)
add_executable(test_memory tests/test_memory.cpp)
add_executable(test_renderer tests/test_renderer.cpp)
add_executable(test_input tests/test_input.cpp)
add_executable(test_file_io tests/test_file_io.cpp)
add_executable(test_collision tests/test_collision.cpp)
add_executable(test_network tests/test_network.cpp)
add_executable(test_serialization tests/test_serialization.cpp)
add_executable(test_ai tests/test_ai.cpp)
add_executable(test_particle tests/test_particle.cpp)
add_executable(test_multiplayer tests/test_multiplayer.cpp)
add_executable(test_profiling tests/test_profiling.cpp)
add_executable(test_integration tests/test_integration.cpp)
add_executable(test_stress tests/test_stress.cpp)
add_executable(test_benchmark tests/test_benchmark.cpp)
add_executable(test_fuzz tests/test_fuzz.cpp)
add_executable(test_crossplatform tests/test_crossplatform.cpp)
add_executable(test_security tests/test_security.cpp)
add_executable(test_audio_enum_sync tests/test_audio_enum_sync.cpp)
target_include_directories(test_audio_enum_sync PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/src)
target_compile_definitions(test_audio_enum_sync PRIVATE ENABLE_AUDIO=0)

add_test(NAME AudioTests COMMAND test_audio)
add_test(NAME AudioIntegrationTests COMMAND test_audio_integration)
add_test(NAME EntityTests COMMAND test_entity)
add_test(NAME AudioBenchmark COMMAND test_audio_benchmark)
add_test(NAME BossTests COMMAND test_boss)
add_test(NAME MemoryTests COMMAND test_memory)
add_test(NAME RendererTests COMMAND test_renderer)
add_test(NAME InputTests COMMAND test_input)
add_test(NAME FileIoTests COMMAND test_file_io)
add_test(NAME CollisionTests COMMAND test_collision)
add_test(NAME NetworkTests COMMAND test_network)
add_test(NAME SerializationTests COMMAND test_serialization)
add_test(NAME AITests COMMAND test_ai)
add_test(NAME ParticleTests COMMAND test_particle)
add_test(NAME MultiplayerTests COMMAND test_multiplayer)
add_test(NAME ProfilingTests COMMAND test_profiling)
add_test(NAME IntegrationTests COMMAND test_integration)
add_test(NAME StressTests COMMAND test_stress)
add_test(NAME BenchmarkTests COMMAND test_benchmark)
add_test(NAME FuzzTests COMMAND test_fuzz)
add_test(NAME CrossPlatformTests COMMAND test_crossplatform)
add_test(NAME SecurityTests COMMAND test_security)
add_test(NAME AudioEnumSyncTests COMMAND test_audio_enum_sync)

# Custom test target
add_custom_target(test COMMENT "Run all tests"
    COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR})