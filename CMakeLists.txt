#project config
cmake_minimum_required(VERSION 3.20)
project(trading_system VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

#cmake variables of paths to use
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(GENERATED_DIRECTORY ${CMAKE_BINARY_DIR}/generated)

#use protobuf package
find_package(Protobuf REQUIRED)
find_package(absl REQUIRED) #googles support cpp lib
set(PROTO_STUB_EVENT ${CMAKE_SOURCE_DIR}/proto/stub_event.proto)
set(PROTO_MARKET_EVENT ${CMAKE_SOURCE_DIR}/proto/market_event.proto) #for the market event struct
set(PROTO_SIGNAL_EVENT ${CMAKE_SOURCE_DIR}/proto/signal_event.proto)

file(MAKE_DIRECTORY ${GENERATED_DIRECTORY}) #make sure the generated folder exists

#create libraries for the #include to work in each file
add_library(PROTO_LIBRARY_STUB ${PROTO_STUB_EVENT})
target_link_libraries(PROTO_LIBRARY_STUB PUBLIC
	protobuf::libprotobuf
	absl::log
	absl::check
	absl::base
	absl::strings
) #build the library and link it with our defined library
protobuf_generate( #run protoc for us
	TARGET PROTO_LIBRARY_STUB #where the file is
	LANGUAGE cpp #we want it to cpp
	PROTOC_OUT_DIR ${GENERATED_DIRECTORY} #required arg so PROTOC_OUT_DIR is NEEDED
)

add_library(PROTO_LIBRARY_MARKET ${PROTO_MARKET_EVENT})
target_link_libraries(PROTO_LIBRARY_MARKET PUBLIC
	protobuf::libprotobuf
	absl::log
	absl::check
	absl::base
	absl::strings
) #build the library and link it with our defined library
protobuf_generate( #run protoc for us
	TARGET PROTO_LIBRARY_MARKET #where the file is
	LANGUAGE cpp #we want it to cpp
	PROTOC_OUT_DIR ${GENERATED_DIRECTORY} #required arg so PROTOC_OUT_DIR is NEEDED
)

add_library(PROTO_LIBRARY_SIGNAL ${PROTO_SIGNAL_EVENT})
target_link_libraries(PROTO_LIBRARY_SIGNAL PUBLIC
	protobuf::libprotobuf
	absl::log
	absl::check
	absl::base
	absl::strings
)
protobuf_generate( #run protoc for us
	TARGET PROTO_LIBRARY_SIGNAL
	LANGUAGE cpp
	PROTOC_OUT_DIR ${GENERATED_DIRECTORY}
)

#create library vars to access
target_include_directories(PROTO_LIBRARY_STUB PUBLIC 
	${GENERATED_DIRECTORY}
	${GENERATED_DIRECTORY}/proto
)
target_include_directories(PROTO_LIBRARY_MARKET PUBLIC 
	${GENERATED_DIRECTORY}
	${GENERATED_DIRECTORY}/proto
) #here is where the library that is compiled actually is as a public, so we have defined a lib exists here at this path
target_include_directories(PROTO_LIBRARY_SIGNAL PUBLIC
	${GENERATED_DIRECTORY}
	${GENERATED_DIRECTORY}/proto
)

#making libraries as a composite of several cpp files to easily link
add_library(core_socket
	src/core/socket/socket.cpp
	src/core/socket/server_socket.cpp
	src/core/socket/client_socket.cpp
	src/core/socket/pipeline_channel.cpp
)
target_include_directories(core_socket PUBLIC ${CMAKE_SOURCE_DIR}/src)

#compile and link with needed libraries
add_executable(market
	src/services/market/main.cpp
	src/services/market/binance_csv_reader.cpp
)
target_include_directories(market PRIVATE ${CMAKE_SOURCE_DIR}/src) #make sure its aware of the hpp location
target_compile_definitions(market PRIVATE PROJECT_ROOT="${CMAKE_SOURCE_DIR}")
target_link_libraries(market PRIVATE PROTO_LIBRARY_MARKET) #once the executable exists, we say btw link with this library
target_link_libraries(market PRIVATE core_socket)

add_executable(strategy 
	src/services/strategy/main.cpp
)
target_link_libraries(strategy PRIVATE PROTO_LIBRARY_MARKET)
target_link_libraries(strategy PRIVATE PROTO_LIBRARY_SIGNAL)
target_link_libraries(strategy PRIVATE core_socket)

add_executable(risk
	src/services/risk/main.cpp
)
target_link_libraries(risk PRIVATE PROTO_LIBRARY_SIGNAL)
target_link_libraries(risk PRIVATE PROTO_LIBRARY_STUB)
target_link_libraries(risk PRIVATE core_socket)

add_executable(order
	src/services/order/main.cpp
)
target_link_libraries(order PRIVATE PROTO_LIBRARY_STUB)
target_link_libraries(order PRIVATE core_socket)

add_executable(executor
	src/services/executor/main.cpp
)
target_link_libraries(executor PRIVATE PROTO_LIBRARY_STUB)
target_link_libraries(executor PRIVATE core_socket)

add_executable(portfolio
	src/services/portfolio/main.cpp
)
target_link_libraries(portfolio PRIVATE PROTO_LIBRARY_STUB)
target_link_libraries(portfolio PRIVATE core_socket)

