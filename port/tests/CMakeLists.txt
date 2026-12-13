function(rs64_add_test name)
    cmake_parse_arguments(ARG "" "" "LIBS" ${ARGN})
    add_executable(${name} ${ARG_UNPARSED_ARGUMENTS})
    target_compile_options(${name} PRIVATE ${RS64_NATIVE_FLAGS})
    target_include_directories(${name} PRIVATE ${RS64_NATIVE_INCLUDES})
    target_link_libraries(${name} PRIVATE ${ARG_LIBS} m)
    add_dependencies(${name} rs64_patched)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

rs64_add_test(test_include_asm test_include_asm.c)
rs64_add_test(test_ultratypes test_ultratypes.c)
rs64_add_test(test_fp_helpers test_fp_helpers.c)
add_test(NAME check_object_count_cases
    COMMAND ${CMAKE_COMMAND} -DWORK=${CMAKE_CURRENT_BINARY_DIR} -DCHECK_SCRIPT=${RS64_ROOT}/port/tests/check_object_count.cmake
    -P ${RS64_ROOT}/port/tests/test_check_object_count.cmake)
rs64_add_test(test_os_thread test_os_thread.c LIBS rs64_os)
set_target_properties(test_os_thread PROPERTIES ENABLE_EXPORTS ON)
