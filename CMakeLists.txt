cmake_minimum_required(VERSION 3.21)
project(nested_coro)


set(CMAKE_CXX_STANDARD 23)
add_compile_options( -Wall -fconcepts-diagnostics-depth=2 )
add_compile_options( -ggdb3 -fno-omit-frame-pointer -frecord-gcc-switches)
add_compile_options(-fsanitize-recover=address -fsanitize=address )
add_link_options(-fsanitize-recover=address -fsanitize=address )

find_package(Boost 1.84.0 REQUIRED COMPONENTS headers json url log_setup log program_options)
IF(Boost_FOUND)
  INCLUDE_DIRECTORIES(${Boost_INCLUDE_DIRS})
  LINK_DIRECTORIES(${Boost_LIBRARY_DIRS})
ENDIF(Boost_FOUND)
#message(STATUS "Boost include dir: ${Boost_INCLUDE_DIRS} ")
#message(STATUS "Boost library dir: ${Boost_LIBRARY_DIRS} ")
#message(STATUS "Link with folowing boost libs: ${Boost_LIBRARIES} ")

find_library(HIREDIS_LIB hiredis)  
find_library(REDIS_PLUS_PLUS_LIB redis++)
include_directories (".")
include_directories(${CMAKE_CURRENT_BINARY_DIR})

 
add_executable(noop_coro noop_coro.cpp)
target_link_libraries(noop_coro
  ${Boost_LIBRARIES}   
  ${HIREDIS_LIB}
  ${REDIS_PLUS_PLUS_LIB} 
  )

