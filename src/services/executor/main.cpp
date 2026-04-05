#include "core/socket/pipeline_channel.hpp"
#include <iostream>
#include <string>

#include <stub_event.pb.h>

int main(int argc, char **argv) {
	if(argc != 3) {
		std::cerr << "Expected 2 args | Recieved " << argc << std::endl;
		return 1;
	}
	const char *inbound_path = argv[1];
	const char *outbound_path = argv[2];

	GOOGLE_PROTOBUF_VERIFY_VERSION;

	auto pipeline_channel = PipelineChannel::create(inbound_path, outbound_path);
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