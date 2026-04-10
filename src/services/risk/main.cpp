#include <arpa/inet.h>
#include "core/ipc/pipeline/pipeline_channel.hpp"
#include "core/ipc/rpc/rpc.hpp"
#include "services/debugger/debug_client.hpp"

#include <iostream>

#include <signal_event.pb.h>
#include <stub_event.pb.h>


int main(int argc, char **argv) {
	GOOGLE_PROTOBUF_VERIFY_VERSION;

	Debug::init(argv[0], debug_protocol::Area::Pipeline);
	Debug::log("starting");

	std::string rpc_path = Socket::path(Socket::Kind::PortfolioRPC);
	RpcClient rpc_client(rpc_path.c_str());
	if(!rpc_client.valid()) {
		Debug::error("failed to connect to portfolio RPC");
		return 1;
	}
	Debug::log("connected portfolio RPC");

	std::string upstream_path = Socket::path(Socket::Kind::Risk).c_str();
	std::string downstream_path = Socket::path(Socket::Kind::Portfolio).c_str();
	PipelineChannel pipeline_channel(upstream_path.c_str(), downstream_path.c_str());
	if(!pipeline_channel.valid()) {
		Debug::error("failed to create pipeline");
		return 1;
	}
	Debug::log("created pipeline channel");

	if(pipeline_channel.accept_upstream()) {
		Debug::errorf("failed to accept upstream connection @ %s", upstream_path.c_str());
		pipeline_channel.close();
		return 1;
	}
	Debug::log("accepted upstream connection");

	while(true) {
		auto result = pipeline_channel.recv_message();
		if(result.status == RecvStatus::Eof) {
			std::cout << "End of file reached\n";
			break;
		}

		if(result.status == RecvStatus::Error) {
			std::cerr << "failed to receive message\n";
			break;
		}

		SignalEvent event;
		if(!event.ParseFromString(result.payload)) {
			std::cerr << "failed to parse SignalEvent\n";
			break;
		}
		std::cout << event.event_time_ms() << " " << static_cast<int>(event.action()) << "\n";

		StubEvent stub;
		stub.set_message("Risk Stub");

		std::string payload;
		if(!stub.SerializeToString(&payload)) {
			std::cerr << "failed to serialize StubEvent\n";
			pipeline_channel.close();
			return 1;
		}
		if(!pipeline_channel.send_message(payload)) {
			std::cerr << "failed to send StubEvent\n";
			pipeline_channel.close();
			return 1;
		}
	}

	std::cout << "Risk Exiting" << std::endl;
	pipeline_channel.close();
	google::protobuf::ShutdownProtobufLibrary();
	return 0;
}