#include "services/debugger/debug_client.hpp"
#include "core/ipc/pipeline/pipeline_channel.hpp"
#include "core/ipc/rpc/rpc.hpp"
#include <iostream>
#include <string>


#include <stub_event.pb.h>

int main(int argc, char **argv) {
	GOOGLE_PROTOBUF_VERIFY_VERSION;
	Debug::init(
		argv[0],
		debug_protocol::Area::Pipeline
	);
	Debug::log("starting");

	std::string rpc_path = Socket::path(Socket::Kind::PortfolioRPC);
	RpcServer rpc_server(rpc_path.c_str());
	if(!rpc_server.valid()) {
		Debug::error("failed to create RPC server");
		return 1;
	}
	Debug::log("created RPC server");
	
	std::string upstream_path = Socket::path(Socket::Kind::Portfolio).c_str();
	PipelineChannel pipeline_channel(upstream_path.c_str(), nullptr);
	if(!pipeline_channel.valid()) {
		Debug::error("failed to create pipeline channel");
		return 1;
	}
	Debug::log("created pipeline channel");
	
	if(!rpc_server.accept_client()) {
		Debug::error("failed to accept RPC client");
		rpc_server.close();
		return 1;
	}
	Debug::log("accepted RPC client");

	if(!pipeline_channel.accept_upstream()) {
		Debug::error("failed to accept upstream connection");
		pipeline_channel.close();
		return 1;
	}
	Debug::log("accepted upstream connection");


	while(true) {
		auto result = pipeline_channel.recv_message();
		if(result.status == RecvStatus::Eof) {
			//Debug::log("EOF reached");
			//break;
		}

		if(result.status == RecvStatus::Error) {
			Debug::error("failed to recieve message");
			return 1;
		}

		StubEvent stub;
		if(!stub.ParseFromString(result.payload)) {
			Debug::error("failed to parse Event");
			return 1;
		}
	}

	Debug::log("exiting");
	pipeline_channel.close();
	google::protobuf::ShutdownProtobufLibrary();
	return 0;
}
