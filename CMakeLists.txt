cmake_minimum_required(VERSION 3.14)
project(canbus-analyzer VERSION 0.1.0 LANGUAGES C CXX)

include(CTest)
enable_testing()

# FLTK (GUI) - required so double-clicking the executable opens the app
set(FLTK_SKIP_FLUID TRUE CACHE BOOL "")
find_package(PkgConfig QUIET)
find_package(FLTK QUIET)
if(NOT FLTK_FOUND AND PkgConfig_FOUND)
  pkg_check_modules(PC_FLTK QUIET fltk)
  if(PC_FLTK_FOUND)
    set(FLTK_LIBRARIES ${PC_FLTK_LIBRARIES})
    set(FLTK_INCLUDE_DIR ${PC_FLTK_INCLUDE_DIRS})
    set(FLTK_FOUND TRUE)
  endif()
endif()
if(NOT FLTK_FOUND)
  message(FATAL_ERROR
    "FLTK not found. The GUI is required so the app opens when you click the executable.\n"
    "Install and reconfigure:\n"
    "  Debian/Ubuntu: sudo apt install libfltk1.3-dev && rm -rf build && mkdir build && cd build && cmake -G Ninja ..\n"
    "  Or run from project root: ./setup.sh")
endif()

# SQLite3 (database)
find_package(SQLite3 QUIET)
if(NOT SQLite3_FOUND)
  find_path(SQLite3_INCLUDE_DIR NAMES sqlite3.h PATHS /usr/include /usr/local/include)
  find_library(SQLite3_LIBRARY NAMES sqlite3 PATHS /usr/lib /usr/lib64 /usr/local/lib)
  if(SQLite3_INCLUDE_DIR AND SQLite3_LIBRARY)
    set(SQLite3_FOUND TRUE)
    set(SQLite3_INCLUDE_DIRS ${SQLite3_INCLUDE_DIR})
    set(SQLite3_LIBRARIES ${SQLite3_LIBRARY})
  endif()
endif()

set(SOURCES_BASE main.cpp include/serialmanager.cpp include/canmessage.cpp include/logdatabase.cpp include/message_queue.cpp include/mainwindow.cpp include/launcherwindow.cpp)

add_executable(canbus-analyzer ${SOURCES_BASE})
target_include_directories(canbus-analyzer PRIVATE ${CMAKE_SOURCE_DIR}/include ${CMAKE_SOURCE_DIR})
if(SQLite3_FOUND)
  target_compile_definitions(canbus-analyzer PRIVATE HAVE_SQLITE=1)
  target_include_directories(canbus-analyzer PRIVATE ${SQLite3_INCLUDE_DIRS})
  target_link_libraries(canbus-analyzer PRIVATE ${SQLite3_LIBRARIES})
endif()

target_compile_definitions(canbus-analyzer PRIVATE HAVE_FLTK=1)
target_include_directories(canbus-analyzer PRIVATE ${FLTK_INCLUDE_DIR})
target_link_libraries(canbus-analyzer PRIVATE ${FLTK_LIBRARIES})

file(MAKE_DIRECTORY logs)

set(CPACK_PROJECT_NAME ${PROJECT_NAME})
set(CPACK_PROJECT_VERSION ${PROJECT_VERSION})
include(CPack)


