cmake_minimum_required(VERSION 3.16)
project(CivSimRules CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Engine-independent: this target builds without Unreal Engine headers or the editor.
file(GLOB CIVSIM_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/Private/*.cpp)
# CivSimModule.cpp is the Unreal module entry point and includes Modules/ModuleManager.h, so it is not headless.
list(FILTER CIVSIM_SOURCES EXCLUDE REGEX "CivSimModule\\.cpp$")
file(GLOB CIVSIM_TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/Tests/*.cpp)

add_executable(CivSimTests ${CIVSIM_SOURCES} ${CIVSIM_TEST_SOURCES})
target_include_directories(CivSimTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Public)
# Test sources are wrapped in this guard so Unreal Build Tool compiles them to nothing.
target_compile_definitions(CivSimTests PRIVATE CIVSIM_HEADLESS_TESTS=1)

enable_testing()
add_test(NAME CivSimRules
         COMMAND CivSimTests "${CMAKE_CURRENT_SOURCE_DIR}/Data")
