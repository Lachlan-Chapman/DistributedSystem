#include "core/socket/pipeline_channel.hpp"
#include <iostream>
#include <string>

#include <stub_event.pb.h>

int main(int argc, char **argv) {
	if(argc != 2) {
		std::cerr << "Expected 1 arg | Recieved " << argc << std::endl;
		return 1;
	}
	const char *inbound_path = argv[1];

	GOOGLE_PROTOBUF_VERIFY_VERSION;

	auto pipeline_channel = PipelineChannel::create(inbound_path, nullptr);
	if(!pipeline_channel) {
		std::cerr << "failed to create pipeline channel" << std::endl;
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
	}

	std::cout << "Portfolio Exiting" << std::endl;
	pipeline_channel->close();
	google::protobuf::ShutdownProtobufLibrary();
	return 0;
}