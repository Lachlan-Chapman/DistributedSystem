#include <arpa/inet.h>
#include "core/socket/pipeline_channel.hpp"

#include <iostream>

#include <signal_event.pb.h>


int main(int argc, char **argv) {
	if(argc != 3) {
		std::cerr << "Expected 2 args | Recieved " << argc << std::endl;
		return 1;
	}
	const char *upstream_socket_path = argv[1];
	const char *downstream_socket_path = argv[2];

	GOOGLE_PROTOBUF_VERIFY_VERSION;

	PipelineChannel pipeline_channel;
		if(!pipeline_channel.bind_and_accept(upstream_socket_path)) {
		std::cerr << "failed to bind/listen on " << upstream_socket_path << std::endl;
		pipeline_channel.close();
		return 1;
	} else {
		std::cout << "listening on " << upstream_socket_path << "\n";
	}

	// if(!pipeline_channel.connect_downstream(downstream_socket_path)) {
	// 	std::cerr << "failed to connect to " << downstream_socket_path << std::endl;
	// 	pipeline_channel.close();
	// 	return 1;
	// } else {
	// 	std::cout << "sending on " << downstream_socket_path << "\n";
	// }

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
			std::cerr << "failed to parse MarketEvent\n";
			break;
		}
		std::cout << event.event_time_ms() << " " << static_cast<int>(event.action()) << "\n";
	}

	std::cout << "risk strategy" << std::endl;
	pipeline_channel.close();
	google::protobuf::ShutdownProtobufLibrary();
	return 0;
}