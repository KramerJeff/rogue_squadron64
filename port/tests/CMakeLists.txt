function(rs64_add_test name)
    add_executable(${name} ${ARGN})
    target_compile_options(${name} PRIVATE ${RS64_NATIVE_FLAGS})
    target_include_directories(${name} PRIVATE ${RS64_NATIVE_INCLUDES})
    target_link_libraries(${name} PRIVATE m)
    add_dependencies(${name} rs64_patched)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

rs64_add_test(test_include_asm test_include_asm.c)
rs64_add_test(test_ultratypes test_ultratypes.c)
rs64_add_test(test_fp_helpers test_fp_helpers.c)
add_test(NAME check_object_count_cases
    COMMAND ${CMAKE_COMMAND} -DWORK=${CMAKE_CURRENT_BINARY_DIR} -DCHECK_SCRIPT=${RS64_ROOT}/port/tests/check_object_count.cmake
    -P ${RS64_ROOT}/port/tests/test_check_object_count.cmake)
