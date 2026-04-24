#include <arpa/inet.h>

#include "services/debugger/debug_client.hpp"
#include "core/ipc/pipeline/pipeline_channel.hpp"
#include "services/analysis/momentum_strategy.hpp"
#include "core/time/time.hpp"

#include <iostream>
#include <cerrno>
#include <cstring>
#include <string>

#include <market_event.pb.h>
#include <analysis_event.pb.h>

int main(int argc, char **argv) {
	int RETURN_STATUS = 0;
	GOOGLE_PROTOBUF_VERIFY_VERSION;

	Debug::init(argv[0], debug_protocol::Area::Pipeline);
	Debug::log("starting");

	std::string upstream_path = Socket::path(Socket::Kind::Analysis).c_str();
	std::string downstream_path = Socket::path(Socket::Kind::Risk).c_str();
	PipelineChannel pipeline_channel(upstream_path.c_str(), downstream_path.c_str());
	
	std::uint64_t sequence = 1;
	MomentumStrategy momentum_strat;
	
	if(!pipeline_channel.valid()) {
		Debug::errorf("failed to create pipline channel @ %s", downstream_path.c_str());
		RETURN_STATUS = 1;
		goto CLEANUP;
	}
	Debug::log("created pipeline channel");

	if(!pipeline_channel.accept_upstream()) {
		Debug::errorf("failed to accept upstream connection @ %s", upstream_path.c_str());
		RETURN_STATUS = 1;
		goto CLEANUP;
	}
	Debug::log("accepted upstream connection");
	
	while(true) {
		auto result = pipeline_channel.recv_message();
		if(result.status == RecvStatus::Eof) {
			Debug::log("EOF reached");
			RETURN_STATUS = 0;
			goto CLEANUP;
		}

		if(result.status == RecvStatus::Error) {
			Debug::error("failed to recieve message");
			RETURN_STATUS = 1;
			goto CLEANUP;
		}

		//the actual event data processing
		MarketEvent event;
		if(!event.ParseFromString(result.payload)) {
			Debug::error("failed to parse MarketEvent");
			RETURN_STATUS = 1;
			goto CLEANUP;
		}
		
		
		std::optional<AnalysisEvent> analysis = momentum_strat.on_market(event);
		if(!analysis) {continue;}

		analysis->set_sequence(sequence++);
		analysis->set_event_time_ms(static_cast<std::uint64_t>(Time::now_ms()));

		std::string payload;
		if(!analysis->SerializeToString(&payload)) {
			Debug::error("failed to serialize AnalysisEvent");
			RETURN_STATUS = 1;
			goto CLEANUP;
		}
		if(!pipeline_channel.send_message(payload)) {
			Debug::error("failed to send AnalysisEvent");
			RETURN_STATUS = 1;
			goto CLEANUP;
		}
	}
	CLEANUP:
		Debug::logf("exiting (%d)", RETURN_STATUS);
		pipeline_channel.close();
		Debug::shutdown();
		google::protobuf::ShutdownProtobufLibrary();
		return 0;
}
