# SPDX-License-Identifier: GPL-3.0-or-later
add_executable(wt_tests test_main.cpp)
target_link_libraries(wt_tests PRIVATE wt_core)
add_test(NAME wt_tests COMMAND wt_tests)
