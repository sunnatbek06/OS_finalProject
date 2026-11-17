cmake_minimum_required(VERSION 3.20)
project(spacecraft_communication C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
if(APPLE)
  message(FATAL_ERROR "Use a Linux VM/container on macOS for the GCC_POSIX port")
endif()
include(FetchContent)
find_package(Threads REQUIRED)
add_library(freertos_config INTERFACE)
target_include_directories(freertos_config INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
set(FREERTOS_PORT GCC_POSIX CACHE STRING "" FORCE)
set(FREERTOS_HEAP 4 CACHE STRING "" FORCE)
if(FREERTOS_KERNEL_PATH)
  add_subdirectory("${FREERTOS_KERNEL_PATH}" "${CMAKE_BINARY_DIR}/freertos_kernel")
else()
  FetchContent_Declare(freertos_kernel
    GIT_REPOSITORY https://github.com/FreeRTOS/FreeRTOS-Kernel.git
    GIT_TAG V11.1.0
    GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(freertos_kernel)
endif()
add_executable(spacecraft_sim src/main.c)
target_link_libraries(spacecraft_sim PRIVATE freertos_kernel Threads::Threads m)
target_compile_options(spacecraft_sim PRIVATE -Wall -Wextra -Wpedantic)

# Separate low-level implementation; the original executable remains available.
add_executable(spacecraft_sim_modular
  src/modular/main.c src/modular/config.c src/modular/runtime.c
  src/modular/producers.c src/modular/workers.c src/modular/mission.c
  src/modular/logging.c src/modular/workload.c)
target_link_libraries(spacecraft_sim_modular PRIVATE freertos_kernel Threads::Threads m)
target_compile_options(spacecraft_sim_modular PRIVATE -Wall -Wextra -Wpedantic)
