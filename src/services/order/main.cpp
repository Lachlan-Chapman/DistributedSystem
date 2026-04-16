#include "services/debugger/debug_client.hpp"
#include "core/ipc/pipeline/pipeline_channel.hpp"
#include <iostream>
#include <string>

#include <risk_event.pb.h>
#include <order_event.pb.h>

int main(int argc, char **argv) {
	GOOGLE_PROTOBUF_VERIFY_VERSION;

	Debug::init(argv[0], debug_protocol::Area::Pipeline);
	Debug::log("starting");

	std::string upstream_path = Socket::path(Socket::Kind::Order).c_str();
	std::string downstream_path = Socket::path(Socket::Kind::Executor).c_str();
	PipelineChannel pipeline_channel(upstream_path.c_str(), downstream_path.c_str());
	
	if(!pipeline_channel.valid()) {
		Debug::errorf("failed to create pipline channel @ %s", downstream_path.c_str());
		Debug::shutdown();
		return 1;
	}
	Debug::log("pipeline created");

	if(!pipeline_channel.accept_upstream()) {
		Debug::errorf("failed to accept upstream connection @ %s", upstream_path.c_str());
		pipeline_channel.close();
		Debug::shutdown();
		return 1;
	}

	std::uint64_t sequence = 1;
	while(true) {
		auto result = pipeline_channel.recv_message();
		if(result.status == RecvStatus::Eof) {
			Debug::log("EOF reached");
			break;
		}

		if(result.status == RecvStatus::Error) {
			Debug::error("failed to recieve message");
			pipeline_channel.close();
			Debug::shutdown();
			return 1;
		}


		RiskEvent event;
		if(!event.ParseFromString(result.payload)) {
			Debug::error("failed to parse RiskEvent");
			pipeline_channel.close();
			Debug::shutdown();
			return 1;
		}

		OrderEvent order;
		order.set_sequence(event.sequence());
		order.set_event_time_ms(event.event_time_ms());

		std::string payload;
		if(!order.SerializeToString(&payload)) {
			Debug::error("failed to serialize OrderEvent");
			pipeline_channel.close();
			Debug::shutdown();
			return 1;
		}
		if(!pipeline_channel.send_message(payload)) {
			Debug::error("failed to send OrderEvent");
			pipeline_channel.close();
			Debug::shutdown();
			return 1;
		}
	}

	Debug::log("exiting");
	pipeline_channel.close();
	Debug::shutdown();
	google::protobuf::ShutdownProtobufLibrary();
	return 0;
}
