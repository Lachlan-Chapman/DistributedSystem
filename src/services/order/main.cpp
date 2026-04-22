#include "services/debugger/debug_client.hpp"
#include "core/ipc/pipeline/pipeline_channel.hpp"
#include "core/time/time.hpp"
#include <iostream>
#include <string>

#include <risk_event.pb.h>
#include <order_event.pb.h>

int main(int argc, char **argv) {
	int RETURN_STATUS = 0;
	GOOGLE_PROTOBUF_VERIFY_VERSION;

	Debug::init(argv[0], debug_protocol::Area::Pipeline);
	Debug::log("starting");

	std::string upstream_path = Socket::path(Socket::Kind::Order).c_str();
	std::string downstream_path = Socket::path(Socket::Kind::Executor).c_str();
	PipelineChannel pipeline_channel(upstream_path.c_str(), downstream_path.c_str());
	
	std::uint64_t sequence = 1;

	if(!pipeline_channel.valid()) {
		Debug::errorf("failed to create pipline channel @ %s", downstream_path.c_str());
		RETURN_STATUS = 1;
		goto CLEANUP;
	}
	Debug::log("pipeline created");

	if(!pipeline_channel.accept_upstream()) {
		Debug::errorf("failed to accept upstream connection @ %s", upstream_path.c_str());
		RETURN_STATUS = 1;
		goto CLEANUP;
	}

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

		RiskEvent risk;
		if(!risk.ParseFromString(result.payload)) {
			Debug::error("failed to parse RiskEvent");
			RETURN_STATUS = 1;
			goto CLEANUP;
		}

		OrderEvent order;
		order.set_sequence(sequence++);
		order.set_event_time_ms(Time::now_ms());

		order.set_symbol(risk.symbol());
		order.set_base_asset(risk.base_asset());
		order.set_quote_asset(risk.quote_asset());
		order.set_reference_price(risk.reference_price());
		order.set_action(risk.action());
		order.set_quantity(risk.quantity());

		std::string payload;
		if(!order.SerializeToString(&payload)) {
			Debug::error("failed to serialize OrderEvent");
			RETURN_STATUS = 1;
			goto CLEANUP;
		}
		if(!pipeline_channel.send_message(payload)) {
			Debug::error("failed to send OrderEvent");
			RETURN_STATUS = 1;
			goto CLEANUP;
		}
	}

	CLEANUP:
		Debug::logf("exiting (%d)", RETURN_STATUS);
		pipeline_channel.close();
		Debug::shutdown();
		google::protobuf::ShutdownProtobufLibrary();
		return RETURN_STATUS;
}
