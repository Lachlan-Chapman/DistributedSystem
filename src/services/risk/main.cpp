#include <arpa/inet.h>
#include "core/socket/pipeline_channel.hpp"

#include <iostream>

#include <signal_event.pb.h>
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
		std::cerr << "failed to create pipeline" << std::endl;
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
			pipeline_channel->close();
			return 1;
		}
		if(!pipeline_channel->send_message(payload)) {
			std::cerr << "failed to send StubEvent\n";
			pipeline_channel->close();
			return 1;
		}
	}

	std::cout << "Risk Exiting" << std::endl;
	pipeline_channel->close();
	google::protobuf::ShutdownProtobufLibrary();
	return 0;
}