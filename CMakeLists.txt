cmake_minimum_required(VERSION 3.24)
project(MPQEditor-cli VERSION 0.1.0 LANGUAGES C CXX)
if(NOT WIN32)
    message(FATAL_ERROR "This CLI currently requires Windows")
endif()

include(FetchContent)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(STORM_UNICODE ON CACHE BOOL "" FORCE)
set(STORM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(STORM_USE_BUNDLED_LIBRARIES ON CACHE BOOL "" FORCE)
set(STORM_SKIP_INSTALL ON CACHE BOOL "" FORCE)
FetchContent_Declare(stormlib
    GIT_REPOSITORY https://github.com/ladislav-zezula/StormLib.git
    GIT_TAG v9.40
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(stormlib)

add_executable(mpq src/main.cpp)
set_target_properties(mpq PROPERTIES OUTPUT_NAME MPQEditor-cli)
target_compile_features(mpq PRIVATE cxx_std_17)
target_compile_definitions(mpq PRIVATE UNICODE _UNICODE NOMINMAX APP_VERSION="${PROJECT_VERSION}")
target_link_libraries(mpq PRIVATE storm)
if(MSVC)
    target_compile_options(mpq PRIVATE /utf-8 /W4)
endif()
install(TARGETS mpq RUNTIME DESTINATION .)
install(FILES LICENSE README.md DESTINATION .)
install(FILES "${stormlib_SOURCE_DIR}/LICENSE" DESTINATION . RENAME StormLib-LICENSE.txt)

include(CTest)
if(BUILD_TESTING)
    add_test(NAME roundtrip COMMAND pwsh -NoProfile -File "${CMAKE_CURRENT_SOURCE_DIR}/tests/roundtrip.ps1" $<TARGET_FILE:mpq>)
endif()
