cmake_minimum_required(VERSION 3.20)
project(trading_system VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
include_directories(${CMAKE_BINARY_DIR}/generated)

add_executable(market_data
	src/services/market_data/main.cpp
	${CMAKE_BINARY_DIR}/generated/market_event.pb.cc	
)

add_executable(strategy 
	src/services/strategy/main.cpp
	${CMAKE_BINARY_DIR}/generated/market_event.pb.cc	
)

find_package(Protobuf REQUIRED)

target_link_libraries(market_data PRIVATE protobuf::libprotobuf)
target_link_libraries(strategy PRIVATE protobuf::libprotobuf)