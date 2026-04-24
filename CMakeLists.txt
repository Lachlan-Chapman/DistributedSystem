#what srouce files make this program exist? add_executable(...)
#what headers can it include? target_include_directories(...)
#what compiled code does it need to link in? add_library(...) + target_link_libraries(...)
#what compile time macros/settings should it set? target_compile_definitions(...)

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


#PROTO EVENT CREATION
find_package(Protobuf REQUIRED)
find_package(absl REQUIRED) #googles support cpp lib

file(MAKE_DIRECTORY ${GENERATED_DIRECTORY})

add_library(LIB_PROTO_EVENTS
	${CMAKE_SOURCE_DIR}/proto/action.proto
	${CMAKE_SOURCE_DIR}/proto/market_event.proto
	${CMAKE_SOURCE_DIR}/proto/analysis_event.proto
	${CMAKE_SOURCE_DIR}/proto/risk_event.proto
	${CMAKE_SOURCE_DIR}/proto/order_event.proto
	${CMAKE_SOURCE_DIR}/proto/fill_event.proto
	${CMAKE_SOURCE_DIR}/proto/portfolio_snapshot.proto
	${CMAKE_SOURCE_DIR}/proto/rpc_request.proto
)

target_link_libraries(LIB_PROTO_EVENTS PUBLIC
	protobuf::libprotobuf
	absl::log
	absl::check
	absl::base
	absl::strings
)

protobuf_generate( #run protoc for us
	TARGET LIB_PROTO_EVENTS
	LANGUAGE cpp
	PROTOC_OUT_DIR ${GENERATED_DIRECTORY} #required arg so PROTOC_OUT_DIR is NEEDED
)

target_include_directories(LIB_PROTO_EVENTS PUBLIC 
	${GENERATED_DIRECTORY}
	${GENERATED_DIRECTORY}/proto
)

#LIBRARIES (code without main() that we use)
add_library(LIB_SOCKET
	src/core/ipc/socket/socket.cpp
	src/core/ipc/socket/server_socket.cpp
	src/core/ipc/socket/client_socket.cpp
	src/core/ipc/pipeline/pipeline_channel.cpp
)
target_include_directories(LIB_SOCKET PUBLIC ${CMAKE_SOURCE_DIR}/src)

add_library(LIB_RPC
	src/core/ipc/rpc/rpc_client.cpp
	src/core/ipc/rpc/rpc_server.cpp
)
target_include_directories(LIB_RPC PUBLIC ${CMAKE_SOURCE_DIR}/src)

add_library(LIB_DEBUGGER
	src/services/debugger/debug_client.cpp
	src/services/debugger/debug_server.cpp
)
target_include_directories(LIB_DEBUGGER PUBLIC ${CMAKE_SOURCE_DIR}/src)

add_library(LIB_TIME
	src/core/time/time.cpp
)
target_include_directories(LIB_TIME PUBLIC ${CMAKE_SOURCE_DIR}/src)

add_library(LIB_ASSET
	src/core/market/asset.cpp
)
target_include_directories(LIB_ASSET PUBLIC ${CMAKE_SOURCE_DIR}/src)

#PROGRAMS
function(target_link_common target)
	target_link_libraries(${target} PRIVATE
		LIB_PROTO_EVENTS
		LIB_SOCKET
		LIB_DEBUGGER
		LIB_TIME
	)
endfunction()

add_executable(socket_paths src/core/ipc/socket/socket_paths.cpp)
target_link_libraries(socket_paths PRIVATE LIB_SOCKET)


#MARKET
add_executable(market
	src/services/market/main.cpp
	src/services/market/binance_csv_reader.cpp
)
target_link_common(market)


#ANALYSIS
add_library(LIB_ANALYSIS src/services/analysis/momentum_strategy.cpp)
target_link_libraries(LIB_ANALYSIS PUBLIC LIB_PROTO_EVENTS)
target_include_directories(LIB_ANALYSIS PUBLIC ${CMAKE_SOURCE_DIR}/src)

add_executable(analysis src/services/analysis/main.cpp)
target_link_common(analysis)
target_link_libraries(analysis PRIVATE LIB_ANALYSIS)


#RISK
add_library(LIB_RISK
	"src/services/risk/portfolio_protection.cpp"
	"src/services/risk/always_action_strategy.cpp"
)
target_link_libraries(LIB_RISK PUBLIC LIB_PROTO_EVENTS)
target_include_directories(LIB_RISK PUBLIC ${CMAKE_SOURCE_DIR}/src)

add_executable(risk src/services/risk/main.cpp)
target_link_common(risk)
target_link_libraries(risk PRIVATE LIB_RPC LIB_RISK LIB_ASSET)


#STRATEGY
add_executable(strategy src/services/strategy/main.cpp)
target_link_common(strategy)
target_link_libraries(strategy PRIVATE LIB_RPC LIB_ASSET)

#ORDER
add_executable(order src/services/order/main.cpp)
target_link_common(order)

add_executable(executor src/services/executor/main.cpp)
target_link_common(executor)


#PORTFOLIO
add_library(LIB_PORTFOLIO src/services/portfolio/portfolio.cpp)
target_link_libraries(LIB_PORTFOLIO PUBLIC LIB_PROTO_EVENTS)
target_include_directories(LIB_PORTFOLIO PUBLIC ${CMAKE_SOURCE_DIR}/src)

add_executable(portfolio src/services/portfolio/main.cpp)
target_link_common(portfolio)
target_link_libraries(portfolio PRIVATE LIB_RPC LIB_PORTFOLIO LIB_ASSET)

add_executable(debugger src/services/debugger/main.cpp)
target_link_libraries(debugger PRIVATE LIB_SOCKET LIB_DEBUGGER)
