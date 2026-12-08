cmake_minimum_required(VERSION 3.20)

get_filename_component(source_dir "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
if(NOT DEFINED BUILD_DIR)
  set(BUILD_DIR "${source_dir}/build")
endif()
get_filename_component(build_dir "${BUILD_DIR}" ABSOLUTE)

if(CMAKE_HOST_WIN32)
  set(platform_options -G "Visual Studio 17 2022" -A x64)
elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
  set(platform_options -DCMAKE_BUILD_TYPE=Release)
else()
  message(FATAL_ERROR "Run the simulator tests on Windows or Linux. See docs/MACOS_SETUP.md for the macOS evidence tools.")
endif()

execute_process(COMMAND "${CMAKE_COMMAND}" -S "${source_dir}" -B "${build_dir}" ${platform_options}
  COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${CMAKE_COMMAND}" --build "${build_dir}" --config Release --parallel 2
  COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${build_dir}" -C Release --parallel 3 --output-on-failure
  COMMAND_ERROR_IS_FATAL ANY)
