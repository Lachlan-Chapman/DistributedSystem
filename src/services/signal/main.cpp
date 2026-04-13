#include <arpa/inet.h>

#include "services/debugger/debug_client.hpp"
#include "core/ipc/pipeline/pipeline_channel.hpp"
#include "services/signal/momentum_strategy.hpp"

#include <iostream>
#include <cerrno>
#include <cstring>
#include <string>


#include <market_event.pb.h>
#include <signal_event.pb.h>





int main(int argc, char **argv) {
	GOOGLE_PROTOBUF_VERIFY_VERSION;

	Debug::init(argv[0], debug_protocol::Area::Pipeline);
	Debug::log("starting");

	std::string upstream_path = Socket::path(Socket::Kind::Signal).c_str();
	std::string downstream_path = Socket::path(Socket::Kind::Risk).c_str();
	PipelineChannel pipeline_channel(upstream_path.c_str(), downstream_path.c_str());
	if(!pipeline_channel.valid()) {
		Debug::errorf("failed to create pipline channel @ %s", downstream_path.c_str());
		Debug::shutdown();
		return 1;
	}
	Debug::log("created pipeline channel");

	if(!pipeline_channel.accept_upstream()) {
		Debug::errorf("failed to accept upstream connection @ %s", upstream_path.c_str());
		pipeline_channel.close();
		Debug::shutdown();
		return 1;
	}
	Debug::log("accepted upstream connection");

	
	std::uint64_t sequence = 1;
	MomentumStrategy momentum_strat;
	while(true) {
		//get data length prefix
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

		//the actual event data processing
		MarketEvent event;
		if(!event.ParseFromString(result.payload)) {
			Debug::error("failed to parse MarketEvent");
			pipeline_channel.close();
			Debug::shutdown();
			return 1;
		}
		
		
		std::optional<SignalEvent> signal = momentum_strat.on_market(event);
		if(!signal) {continue;}

		signal->set_sequence(sequence++);
		std::string payload;
		if(!signal->SerializeToString(&payload)) {
			Debug::error("failed to serialize SignalEvent");
			pipeline_channel.close();
			Debug::shutdown();
			return 1;
		}
		if(!pipeline_channel.send_message(payload)) {
			Debug::error("failed to send SignalEvent");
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
