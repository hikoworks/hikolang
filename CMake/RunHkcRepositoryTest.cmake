file(REMOVE_RECURSE "${TEST_DIR}")
file(MAKE_DIRECTORY "${TEST_DIR}/source/nested" "${TEST_DIR}/source/_ignored")
file(WRITE "${TEST_DIR}/source/first.hkm" "program \"first\"\nfn main() { return __i32_1; }\n")
file(WRITE "${TEST_DIR}/source/nested/second.hkm" "program \"second\"\nfn main() { return __i32_2; }\n")
file(WRITE "${TEST_DIR}/source/nested/shared.hkm" "module shared\n")
file(WRITE "${TEST_DIR}/source/nested/disabled.hkm" "program \"disabled\" if false\n")
file(WRITE "${TEST_DIR}/source/_ignored/invalid.hkm" "not a declaration\n")

execute_process(
    COMMAND "${HKC}" "--source-dir=${TEST_DIR}/source" "--output-dir=${TEST_DIR}/bin"
    RESULT_VARIABLE result)
if(NOT result STREQUAL "0")
    message(FATAL_ERROR "hkc failed: ${result}")
endif()

foreach(program IN ITEMS first second)
    execute_process(COMMAND "${TEST_DIR}/bin/${program}${EXECUTABLE_SUFFIX}" RESULT_VARIABLE result)
    if(NOT result STREQUAL "5")
        message(FATAL_ERROR "Expected ${program} to exit with 5, got: ${result}")
    endif()
endforeach()
if(EXISTS "${TEST_DIR}/bin/disabled${EXECUTABLE_SUFFIX}")
    message(FATAL_ERROR "Disabled program was generated")
endif()
if(EXISTS "${TEST_DIR}/bin/shared${EXECUTABLE_SUFFIX}")
    message(FATAL_ERROR "Module was generated as a program")
endif()

file(WRITE "${TEST_DIR}/source/nested/broken.hkm" "not a declaration\n")
execute_process(
    COMMAND "${HKC}" "--source-dir=${TEST_DIR}/source" "--output-dir=${TEST_DIR}/bin"
    RESULT_VARIABLE result)
if(result STREQUAL "0")
    message(FATAL_ERROR "hkc accepted a malformed prologue")
endif()

file(WRITE "${TEST_DIR}/source/nested/broken.hkm" "program \"broken\"\ninvalid\n")
execute_process(
    COMMAND "${HKC}" "--source-dir=${TEST_DIR}/source" "--output-dir=${TEST_DIR}/bin"
    RESULT_VARIABLE result)
if(result STREQUAL "0")
    message(FATAL_ERROR "hkc accepted a malformed program body")
endif()

file(REMOVE "${TEST_DIR}/source/nested/broken.hkm")
file(WRITE "${TEST_DIR}/source/nested/duplicate.hkm" "program \"first\"\n")
execute_process(
    COMMAND "${HKC}" "--source-dir=${TEST_DIR}/source" "--output-dir=${TEST_DIR}/bin"
    RESULT_VARIABLE result)
if(result STREQUAL "0")
    message(FATAL_ERROR "hkc accepted duplicate program names")
endif()
