#include "services/debugger/debug_client.hpp"
#include "core/ipc/pipeline/pipeline_channel.hpp"
#include <iostream>
#include <string>

#include <stub_event.pb.h>

int main(int argc, char **argv) {
	GOOGLE_PROTOBUF_VERIFY_VERSION;

	Debug::init(argv[0], debug_protocol::Area::Pipeline);
	Debug::log("starting");

	std::string upstream_path = Socket::path(Socket::Kind::Executor).c_str();
	std::string downstream_path = Socket::path(Socket::Kind::Portfolio).c_str();
	auto pipeline_channel = PipelineChannel::create(upstream_path.c_str(), downstream_path.c_str());
	if(!pipeline_channel) {
		Debug::error("failed to create pipeline channel");
		return 1;
	}

	while(true) {
		auto result = pipeline_channel->recv_message();
		if(result.status == RecvStatus::Eof) {
			std::cout << "End of file reached\n";
			break;
		}

		if(result.status == RecvStatus::Error) {
			std::cerr << "failed to receive message\n";
			return 1;
		}

		StubEvent stub;
		if(!stub.ParseFromString(result.payload)) {
			std::cerr << "failed to parse MarketEvent\n";
			return 1;
		}

		std::cout << "Stub Message: " << stub.message() << std::endl;
		stub.set_message("Executor Stub");
		std::string payload;
		if(!stub.SerializeToString(&payload)) {
			std::cerr << "failed to serialize SignalEvent\n";
			pipeline_channel->close();
			return 1;
		}
		if(!pipeline_channel->send_message(payload)) {
			std::cerr << "failed to send SignalEvent\n";
			pipeline_channel->close();
			return 1;
		}
	}

	std::cout << "Executor Exiting" << std::endl;
	pipeline_channel->close();
	google::protobuf::ShutdownProtobufLibrary();
	return 0;
}
