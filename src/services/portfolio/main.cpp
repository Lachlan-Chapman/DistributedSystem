#include "services/debugger/debug_client.hpp"
#include "core/ipc/pipeline/pipeline_channel.hpp"
#include "core/ipc/rpc/rpc.hpp"

#include "services/portfolio/portfolio.hpp"

#include <iostream>
#include <string>

#include <stub_event.pb.h>
#include <fill_event.pb.h>
#include <portfolio_snapshot.pb.h>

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
		rpc_server.close();
		Debug::shutdown();
		return 1;
	}
	Debug::log("created RPC server");
	
	std::string upstream_path = Socket::path(Socket::Kind::Portfolio).c_str();
	PipelineChannel pipeline_channel(upstream_path.c_str(), nullptr);
	if(!pipeline_channel.valid()) {
		Debug::error("failed to create pipeline channel");
		pipeline_channel.close();
		rpc_server.close();
		Debug::shutdown();
		return 1;
	}
	Debug::log("created pipeline channel");
	
	if(!rpc_server.accept_client()) {
		Debug::error("failed to accept RPC client");
		rpc_server.close();
		Debug::shutdown();
		return 1;
	}
	Debug::log("accepted RPC client");

	if(!pipeline_channel.accept_upstream()) {
		Debug::error("failed to accept upstream connection");
		pipeline_channel.close();
		rpc_server.close();
		Debug::shutdown();
		return 1;
	}
	Debug::log("accepted upstream connection");

	Portfolio portfolio;
	portfolio.set_balance("BTCUSDT", 1250.0);

	while(true) {
		auto request = rpc_server.recv_request();
		if(request.status == RecvStatus::Error) {
			Debug::error("failed to recieve request");
			rpc_server.close();
			return 1;
		}
		StubEvent stub;
		if(!stub.ParseFromString(request.payload)) {
			Debug::error("failed to parse StubEvent");
			rpc_server.close();
			return 1;
		}
		if(stub.message() == "get_snapshot") {
			PortfolioSnapshot snapshot = portfolio.snapshot();
			std::string snapshot_payload;
			if(!snapshot.SerializeToString(&snapshot_payload)) {
				Debug::error("failed to serailise PortfolioSnapshot");
				rpc_server.close();
			}
			if(!rpc_server.send_response(snapshot_payload)) {
				Debug::error("failed to send PortfolioSnapshot");
				rpc_server.close();
				return 1;
			}
			Debug::log("sent PortfolioSnapshot");
		} else {
			Debug::warnf("rpc request has no match :%s:", stub.message().c_str());
		}

		auto result = pipeline_channel.recv_message();
		if(result.status == RecvStatus::Eof) {
			Debug::log("EOF reached");
			break;
		}

		if(result.status == RecvStatus::Error) {
			Debug::error("failed to recieve message");
			pipeline_channel.close();
			rpc_server.close();
			Debug::shutdown();
			return 1;
		}

		FillEvent event;
		if(!event.ParseFromString(result.payload)) {
			Debug::error("failed to parse FillEvent");
			pipeline_channel.close();
			rpc_server.close();
			Debug::shutdown();
			return 1;
		}
	}

	Debug::log("exiting");
	pipeline_channel.close();
	rpc_server.close();
	Debug::shutdown();
	google::protobuf::ShutdownProtobufLibrary();
	return 0;
}
