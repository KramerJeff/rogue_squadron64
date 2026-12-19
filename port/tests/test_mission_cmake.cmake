set(root ${WORK}/mission_cmake_fixture)
file(REMOVE_RECURSE ${root})
file(MAKE_DIRECTORY ${root})
file(WRITE ${root}/rom.z64 "")
file(WRITE ${root}/script.txt "")
file(WRITE ${root}/fake_rs64 "#!/bin/sh\necho \"args: $*\"\necho \"milestone: mission_frame\"\necho \"mission result 1\"\n")
file(CHMOD ${root}/fake_rs64 PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)

function(run_case expected label)
    execute_process(
        COMMAND ${CMAKE_COMMAND} -DRS64=${root}/fake_rs64 -DDEFAULT_ROM=${root}/rom.z64 -DWORK=${root} -DNAME=case
            -DSCRIPT=${root}/script.txt ${ARGN} -P ${MISSION_SCRIPT}
        RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(expected EQUAL 0 AND NOT rc EQUAL 0)
        message(FATAL_ERROR "${label}: expected pass, got ${rc}\n${out}${err}")
    elseif(NOT expected EQUAL 0 AND rc EQUAL 0)
        message(FATAL_ERROR "${label}: expected failure, got pass\n${out}${err}")
    endif()
endfunction()

run_case(0 "a counted milestone with its lines" "-DMILESTONE=mission_frame#1" "-DEXPECT=mission result 1\@@milestone: mission_frame")
run_case(1 "a missing expected line" "-DMILESTONE=mission_frame#1" "-DEXPECT=mission result 1\@@milestone: results_screen")
run_case(1 "a missing exit milestone" "-DMILESTONE=bridge")
run_case(0 "extra arguments reach rs64" "-DMILESTONE=mission_frame" "-DARGS=--complete-mission\@@600" "-DEXPECT=--headless --timeout 900 --complete-mission 600")
run_case(0 "the mission timeout defaults to 900" "-DMILESTONE=mission_frame" "-DEXPECT=--timeout 900")
run_case(0 "a given timeout reaches rs64" "-DMILESTONE=mission_frame" "-DTIMEOUT=1800" "-DEXPECT=--timeout 1800")

file(WRITE ${root}/same_rs64 "#!/bin/sh\necho \"args: $*\"\necho \"milestone: mission_frame\"\necho \"frame 60 pos 1 2 3\"\necho \"frame 120 pos 4 5 6\"\n")
file(WRITE ${root}/differ_rs64 "#!/bin/sh\necho \"milestone: mission_frame\"\necho \"frame 60 pos 1 2 3\"\nif [ -f ${root}/ran ]; then echo \"frame 120 pos 4 5 7\"; else touch ${root}/ran; echo \"frame 120 pos 4 5 6\"; fi\n")
file(WRITE ${root}/noframe_rs64 "#!/bin/sh\necho \"milestone: mission_frame\"\n")
foreach(f same_rs64 differ_rs64 noframe_rs64)
    file(CHMOD ${root}/${f} PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
endforeach()

function(run_repeat expected label fake)
    file(REMOVE ${root}/ran)
    execute_process(
        COMMAND ${CMAKE_COMMAND} -DRS64=${root}/${fake} -DDEFAULT_ROM=${root}/rom.z64 -DWORK=${root} -DNAME=repeat
            -DSCRIPT=${root}/script.txt "-DMILESTONE=mission_frame#2" ${ARGN} -P ${REPEAT_SCRIPT}
        RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(expected EQUAL 0 AND NOT rc EQUAL 0)
        message(FATAL_ERROR "${label}: expected pass, got ${rc}\n${out}${err}")
    elseif(NOT expected EQUAL 0 AND rc EQUAL 0)
        message(FATAL_ERROR "${label}: expected failure, got pass\n${out}${err}")
    endif()
    set(repeat_out "${out}${err}" PARENT_SCOPE)
endfunction()

run_repeat(0 "two runs with the same frame lines" same_rs64 "-DARGS=--fixed-step")
if(NOT repeat_out MATCHES "--fixed-step")
    message(FATAL_ERROR "repeat: extra arguments did not reach rs64\n${repeat_out}")
endif()
if(NOT EXISTS ${root}/repeat_1_save OR NOT EXISTS ${root}/repeat_2_save)
    message(FATAL_ERROR "repeat: each run needs its own save folder")
endif()
run_repeat(1 "two runs whose frame lines differ" differ_rs64)
run_repeat(1 "runs with no frame line" noframe_rs64)
run_repeat(1 "a missing exit milestone" same_rs64 "-DMILESTONE=bridge")
message(STATUS "mission_repeat.cmake fixture cases pass")
