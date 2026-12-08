include(../common/register.cmake)
add_platform_tests(windows)
add_mission(windows_dynamic dynamic 0 16 100 ON)
add_mission(windows_static static 0 16 3000 OFF)
add_mission(windows_equal equal 0 16 100 OFF)
add_mission(windows_inverted_service inverted 20000 2 100 ON)

add_test(NAME windows_unicode_paths COMMAND "${CMAKE_COMMAND}"
  "-DSIM=$<TARGET_FILE:spacecraft_sim>" "-DTOOLS=$<TARGET_FILE:spacecraft_tools>"
  "-DRESULT_DIR=${CMAKE_CURRENT_BINARY_DIR}/evidence/한글 경로"
  "-DBIN_DIR=${CMAKE_CURRENT_BINARY_DIR}/실행 파일"
  -P "${CMAKE_CURRENT_SOURCE_DIR}/unicode_paths.cmake")
set_tests_properties(windows_unicode_paths PROPERTIES TIMEOUT 120 RESOURCE_LOCK scheduler)
