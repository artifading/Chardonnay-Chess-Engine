add_executable(test_core test_core.cpp)
target_link_libraries(test_core PRIVATE chardonnay_core)
add_test(NAME core COMMAND test_core)

add_executable(test_perft test_perft.cpp)
target_link_libraries(test_perft PRIVATE chardonnay_core)
add_test(NAME perft COMMAND test_perft)
# Exit code 77 = "move generation not implemented yet" -> reported as skipped, not failed.
set_tests_properties(perft PROPERTIES SKIP_RETURN_CODE 77 LABELS perft)
