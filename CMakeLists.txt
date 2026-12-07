cmake_minimum_required(VERSION 3.20)
project(spacecraft_communication LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
if(MSVC AND NOT DEFINED CMAKE_MSVC_RUNTIME_LIBRARY)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
include(CTest)
option(SPACECRAFT_HOST_TOOLS_ONLY "Build C evidence tools without a scheduler" OFF)

function(spacecraft_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4)
    target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
  endif()
endfunction()

add_library(spacecraft_config STATIC src/modular/config.c)
target_include_directories(spacecraft_config PUBLIC src/modular)
spacecraft_warnings(spacecraft_config)

if(NOT SPACECRAFT_HOST_TOOLS_ONLY)
  if(WIN32)
    set(host_port MSVC_MINGW)
  elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(host_port GCC_POSIX)
    find_package(Threads REQUIRED)
  else()
    message(FATAL_ERROR "The simulator supports Windows and Linux. On macOS, use a Linux VM or configure -DSPACECRAFT_HOST_TOOLS_ONLY=ON.")
  endif()

  include(FetchContent)
  add_library(freertos_config INTERFACE)
  target_include_directories(freertos_config INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
  set(FREERTOS_PORT "${host_port}" CACHE STRING "FreeRTOS host port" FORCE)
  set(FREERTOS_HEAP 4 CACHE STRING "FreeRTOS heap implementation" FORCE)
  if(FREERTOS_KERNEL_PATH)
    add_subdirectory("${FREERTOS_KERNEL_PATH}" "${CMAKE_BINARY_DIR}/freertos_kernel")
  else()
    FetchContent_Declare(freertos_kernel
      GIT_REPOSITORY https://github.com/FreeRTOS/FreeRTOS-Kernel.git
      GIT_TAG V11.1.0
      GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(freertos_kernel)
  endif()

  add_library(spacecraft_runtime STATIC
    src/modular/runtime.c src/modular/producers.c src/modular/workers.c
    src/modular/mission.c src/modular/logging.c src/modular/workload.c)
  target_link_libraries(spacecraft_runtime PUBLIC spacecraft_config freertos_kernel)
  if(NOT WIN32)
    target_link_libraries(spacecraft_runtime PRIVATE Threads::Threads)
  endif()
  spacecraft_warnings(spacecraft_runtime)

  foreach(target spacecraft_sim spacecraft_sim_modular)
    add_executable(${target} src/modular/main.c)
    target_link_libraries(${target} PRIVATE spacecraft_runtime)
    spacecraft_warnings(${target})
  endforeach()

  if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_executable(spacecraft_sim_legacy EXCLUDE_FROM_ALL src/main.c)
    target_link_libraries(spacecraft_sim_legacy PRIVATE freertos_kernel Threads::Threads)
    spacecraft_warnings(spacecraft_sim_legacy)
  endif()
endif()

add_library(spacecraft_evidence STATIC tools/trace.c tools/metrics.c)
target_include_directories(spacecraft_evidence PUBLIC tools)
spacecraft_warnings(spacecraft_evidence)

if(WIN32)
  set(process_source tools/process_windows.c)
else()
  set(process_source tools/process_posix.c)
endif()
add_executable(spacecraft_tools
  tools/main.c tools/experiments.c tools/dashboard.c tools/review.c
  tools/files.c ${process_source})
target_link_libraries(spacecraft_tools PRIVATE spacecraft_evidence spacecraft_config)
target_compile_definitions(spacecraft_tools PRIVATE SPACECRAFT_CMAKE="${CMAKE_COMMAND}")
spacecraft_warnings(spacecraft_tools)

if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
