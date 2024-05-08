cmake_minimum_required(VERSION 3.5.0)
project(canbus-analyzer VERSION 0.1.0 LANGUAGES C CXX)

include(CTest)
enable_testing()

set(SOURCES main.cpp include/serialmanager.cpp)
add_executable(canbus-analyzer ${SOURCES})

set(CPACK_PROJECT_NAME ${PROJECT_NAME})
set(CPACK_PROJECT_VERSION ${PROJECT_VERSION})
include(CPack)


