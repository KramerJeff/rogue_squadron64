set(rom "$ENV{RS64_ROM}")
if(NOT rom)
    set(rom "${DEFAULT_ROM}")
endif()
if(NOT EXISTS "${rom}")
    message("SKIP: no ROM at ${rom}; set RS64_ROM")
    return()
endif()
execute_process(
    COMMAND "${PYTHON}" -B "${GOLDEN}" check "${RS64}" "${rom}" "${NAME}" --timeout "${TIMEOUT}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err)
message("${out}${err}")
if(result EQUAL 77)
    return()
endif()
if(NOT result EQUAL 0)
    message(FATAL_ERROR "${NAME} does not match its golden image")
endif()
