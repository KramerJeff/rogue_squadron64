cmake_minimum_required(VERSION 3.20)
project(rs64_native C)

set(RS64_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)

set(RS64_NATIVE_FLAGS
    -std=gnu89
    -DTARGET_NATIVE
    -D_LANGUAGE_C
    -DAVOID_UB
    -ffreestanding
    -fno-builtin
    -fno-strict-aliasing
    -fwrapv
    -fcommon
    -Wno-int-conversion
    -Wno-incompatible-pointer-types
    -Wno-incompatible-function-pointer-types
    -Wno-implicit-function-declaration
    -Wno-pointer-to-int-cast
    -Wno-int-to-pointer-cast
)

set(RS64_NATIVE_INCLUDES
    ${RS64_ROOT}/port/include
    ${RS64_ROOT}/include
    ${RS64_ROOT}/ultralib/include
)

enable_testing()
add_subdirectory(tests)

file(GLOB_RECURSE RS64_GAME_SOURCES CONFIGURE_DEPENDS ${RS64_ROOT}/src/*.c)
add_library(rs64_game OBJECT ${RS64_GAME_SOURCES})
target_compile_options(rs64_game PRIVATE ${RS64_NATIVE_FLAGS})
target_include_directories(rs64_game PRIVATE ${RS64_NATIVE_INCLUDES})

file(GENERATE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/rs64_game_objects.txt
    CONTENT "$<JOIN:$<TARGET_OBJECTS:rs64_game>,\n>\n")

add_test(NAME native_object_count
    COMMAND ${CMAKE_COMMAND} -DRS64_ROOT=${RS64_ROOT} -DOBJECT_LIST=${CMAKE_CURRENT_BINARY_DIR}/rs64_game_objects.txt
    -P ${RS64_ROOT}/port/tests/check_object_count.cmake)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(NAME undefined_symbols_current
    COMMAND ${Python3_EXECUTABLE} ${RS64_ROOT}/tools/port/undefined_symbols.py --check ${CMAKE_CURRENT_BINARY_DIR})
add_test(NAME undefined_symbols_tool
    COMMAND ${Python3_EXECUTABLE} ${RS64_ROOT}/tools/port/test_undefined_symbols.py)
