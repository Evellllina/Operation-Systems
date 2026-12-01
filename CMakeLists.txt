cmake_minimum_required(VERSION 3.16)
project(Lab6_7_8 LANGUAGES CXX)

find_path(ZMQ_INCLUDE_DIR zmq.h)
find_library(ZMQ_LIBRARY zmq)
if(NOT ZMQ_INCLUDE_DIR OR NOT ZMQ_LIBRARY)
    message(FATAL_ERROR "Install libzmq3-dev to build this project")
endif()

add_library(messages common/messages.cpp common/mailbox.cpp)
target_compile_features(messages PUBLIC cxx_std_17)
target_include_directories(messages PUBLIC common ${ZMQ_INCLUDE_DIR})
target_link_libraries(messages PUBLIC ${ZMQ_LIBRARY})

add_executable(controller controller/main.cpp)
add_executable(worker worker/main.cpp)
target_link_libraries(controller PRIVATE messages)
target_link_libraries(worker PRIVATE messages)
add_dependencies(controller worker)

foreach(target messages controller worker)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
endforeach()
