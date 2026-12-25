# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Tests that once passed only when others ran before them (https://github.com/Draiget/scfa-re/issues/923), each in a
# process of its own: the whole program passes also without the step of its set-up that they need.
# Included behind the program's entry on Windows (CMakeLists.txt beside this file) and on the other systems
# (cmake/ScfaPosix.cmake).
foreach(_test IN ITEMS
        ReflectionRefAdapters.NullObjectsKeepTheDeclaredType
        ReflectionRegistry.OldBoostPointerNamesBecomeTheCurrentOnes
        ReflectionRegistry.UnknownAndNullNamesFindNothing)
  add_test(NAME "reflection_alone.${_test}" COMMAND scfa_reflection_tests "--gtest_filter=${_test}")
  # A test that is gone would run as none, which GoogleTest calls a success.
  set_tests_properties("reflection_alone.${_test}" PROPERTIES
    LABELS "Reflection" FAIL_REGULAR_EXPRESSION "\\[  PASSED  \\] 0 tests")
endforeach()
set_tests_properties(reflection PROPERTIES LABELS "Reflection")
