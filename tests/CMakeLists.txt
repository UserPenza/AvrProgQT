set(AVRPROGQT_TESTS_DIR "${CMAKE_SOURCE_DIR}/tests")

function(avrprogqt_add_test name)
    add_executable(${name} ${name}.cpp testutil.h)
    target_link_libraries(${name} PRIVATE avrprogqt_core Qt6::Test)
    target_compile_definitions(${name} PRIVATE AVRPROGQT_TESTS_DIR="${AVRPROGQT_TESTS_DIR}")
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;AVRPROGQT_DATA_DIR=${CMAKE_SOURCE_DIR}/data"
        TIMEOUT 120)
endfunction()

avrprogqt_add_test(test_conf)
avrprogqt_add_test(test_cmdline)
avrprogqt_add_test(test_language)
avrprogqt_add_test(test_presets)
avrprogqt_add_test(test_settings)
avrprogqt_add_test(test_avrsize)
avrprogqt_add_test(test_runner)
avrprogqt_add_test(test_fuses)
avrprogqt_add_test(test_fusedecode)
avrprogqt_add_test(test_paths)

# UI tests: link the same UI library as the application.
add_executable(test_ui test_ui.cpp testutil.h)
target_link_libraries(test_ui PRIVATE avrprogqt_ui Qt6::Test)
target_compile_definitions(test_ui PRIVATE AVRPROGQT_TESTS_DIR="${AVRPROGQT_TESTS_DIR}")
add_test(NAME test_ui COMMAND test_ui)
set_tests_properties(test_ui PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;AVRPROGQT_DATA_DIR=${CMAKE_SOURCE_DIR}/data"
    TIMEOUT 180)

# Optional hardware acceptance test (real USBasp + ATtiny13), skipped by default.
add_executable(test_hw test_hw.cpp testutil.h)
target_link_libraries(test_hw PRIVATE avrprogqt_ui Qt6::Test)
target_compile_definitions(test_hw PRIVATE AVRPROGQT_TESTS_DIR="${AVRPROGQT_TESTS_DIR}")
add_test(NAME test_hw COMMAND test_hw)
set_tests_properties(test_hw PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;AVRPROGQT_DATA_DIR=${CMAKE_SOURCE_DIR}/data"
    TIMEOUT 300)
