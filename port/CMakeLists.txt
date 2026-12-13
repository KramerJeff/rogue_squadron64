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
