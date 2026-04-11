#include <arpa/inet.h>
#include "core/ipc/pipeline/pipeline_channel.hpp"
#include "core/ipc/rpc/rpc.hpp"
#include "services/debugger/debug_client.hpp"

#include <iostream>

#include <signal_event.pb.h>
#include <risk_event.pb.h>


int main(int argc, char **argv) {
	GOOGLE_PROTOBUF_VERIFY_VERSION;

	Debug::init(argv[0], debug_protocol::Area::Pipeline);
	Debug::log("starting");

	std::string rpc_path = Socket::path(Socket::Kind::PortfolioRPC);
	RpcClient rpc_client(rpc_path.c_str());
	if(!rpc_client.valid()) {
		Debug::error("failed to connect to portfolio RPC");
		Debug::shutdown();
		return 1;
	}
	Debug::log("connected portfolio RPC");

	std::string upstream_path = Socket::path(Socket::Kind::Risk).c_str();
	std::string downstream_path = Socket::path(Socket::Kind::Order).c_str();
	PipelineChannel pipeline_channel(upstream_path.c_str(), downstream_path.c_str());
	if(!pipeline_channel.valid()) {
		Debug::errorf("failed to create pipline channel @ %s", downstream_path.c_str());
		rpc_client.close();
		Debug::shutdown();
		return 1;
	}
	Debug::log("created pipeline channel");

	if(!pipeline_channel.accept_upstream()) {
		Debug::errorf("failed to accept upstream connection @ %s", upstream_path.c_str());
		pipeline_channel.close();
		rpc_client.close();
		Debug::shutdown();
		return 1;
	}
	Debug::log("accepted upstream connection");

	while(true) {
		auto result = pipeline_channel.recv_message();
		if(result.status == RecvStatus::Eof) {
			Debug::log("EOF reached");
			break;
		}

		if(result.status == RecvStatus::Error) {
			Debug::error("failed to recieve message");
			pipeline_channel.close();
			rpc_client.close();
			Debug::shutdown();
			return 1;
		}

		SignalEvent event;
		if(!event.ParseFromString(result.payload)) {
			Debug::error("failed to parse SignalEvent");
			pipeline_channel.close();
			rpc_client.close();
			Debug::shutdown();
			return 1;
		}


		RiskEvent risk;
		risk.set_sequence(event.sequence());
		risk.set_event_time_ms(event.event_time_ms());

		std::string payload;
		if(!risk.SerializeToString(&payload)) {
			Debug::error("failed to serialize RiskEvent");
			pipeline_channel.close();
			rpc_client.close();
			Debug::shutdown();
			return 1;
		}
		if(!pipeline_channel.send_message(payload)) {
			Debug::error("failed to send RiskEvent");
			pipeline_channel.close();
			rpc_client.close();
			Debug::shutdown();
			return 1;
		}
	}

	Debug::log("exiting");
	pipeline_channel.close();
	rpc_client.close();
	Debug::shutdown();
	google::protobuf::ShutdownProtobufLibrary();
	return 0;
}
