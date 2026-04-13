#include <arpa/inet.h>
#include "core/ipc/pipeline/pipeline_channel.hpp"
#include "core/ipc/rpc/rpc.hpp"
#include "services/debugger/debug_client.hpp"

#include "services/risk/always_action_strategy.hpp"
#include "services/risk/portfolio_protection.hpp"

#include <iostream>

#include <stub_event.pb.h>
#include <signal_event.pb.h>
#include <risk_event.pb.h>
#include <portfolio_snapshot.pb.h>


int main(int argc, char **argv) {
	GOOGLE_PROTOBUF_VERIFY_VERSION;

	Debug::init(argv[0], debug_protocol::Area::Pipeline);
	Debug::log("starting");

	std::string rpc_path = Socket::path(Socket::Kind::PortfolioRPC);
	RpcClient rpc_client(rpc_path.c_str());
	if(!rpc_client.valid()) {
		Debug::error("failed to connect to portfolio RPC");
		Debug::shutdown();
		return 1;
	}
	Debug::log("connected portfolio RPC");

	std::string upstream_path = Socket::path(Socket::Kind::Risk).c_str();
	std::string downstream_path = Socket::path(Socket::Kind::Order).c_str();
	PipelineChannel pipeline_channel(upstream_path.c_str(), downstream_path.c_str());
	if(!pipeline_channel.valid()) {
		Debug::errorf("failed to create pipline channel @ %s", downstream_path.c_str());
		rpc_client.close();
		Debug::shutdown();
		return 1;
	}
	Debug::log("created pipeline channel");

	if(!pipeline_channel.accept_upstream()) {
		Debug::errorf("failed to accept upstream connection @ %s", upstream_path.c_str());
		pipeline_channel.close();
		rpc_client.close();
		Debug::shutdown();
		return 1;
	}
	Debug::log("accepted upstream connection");

	std::uint64_t sequence = 1;
	AlwaysAction always_action;
	PortfolioProtection portfolio_protection;
	while(true) {
		auto result = pipeline_channel.recv_message();
		if(result.status == RecvStatus::Eof) {
			Debug::log("EOF reached");
			break;
		}

		if(result.status == RecvStatus::Error) {
			Debug::error("failed to recieve message");
			pipeline_channel.close();
			rpc_client.close();
			Debug::shutdown();
			return 1;
		}

		SignalEvent signal;
		if(!signal.ParseFromString(result.payload)) {
			Debug::error("failed to parse SignalEvent");
			pipeline_channel.close();
			rpc_client.close();
			Debug::shutdown();
			return 1;
		}

		std::optional<RiskEvent> risk = always_action.on_signal(signal);
		if(!risk) {continue;}

		risk->set_sequence(sequence++);
		risk->set_event_time_ms(signal.event_time_ms());

		//request portfolio snapshot
		StubEvent snapshot_request;
		snapshot_request.set_message("get_snapshot");
		std::string payload;
		if(!snapshot_request.SerializeToString(&payload)) {
			Debug::error("failed to serialize StubEvent");
			pipeline_channel.close();
			rpc_client.close();
			Debug::shutdown();
			return 1;
		}
		if(!rpc_client.send_request(payload)) {
			Debug::error("failed to send StubEvent");
			pipeline_channel.close();
			rpc_client.close();
			Debug::shutdown();
			return 1;
		}
		Debug::log("sent rpc rquest");
		//get PortfolioSnapshot response
		RecvMessageResult recv_result = rpc_client.recv_response();
		if(recv_result.status != RecvStatus::Ok) {
			Debug::error("failed to recieve PortfolioSnapshot");
			pipeline_channel.close();
			rpc_client.close();
			Debug::shutdown();
			return 1;
		}
		
		//convert to PortfolioSnapshot event
		PortfolioSnapshot snapshot;
		if(!snapshot.ParseFromString(recv_result.payload)) {
			Debug::error("failed to parse PortfolioSnapshot");
			pipeline_channel.close();
			rpc_client.close();
			Debug::shutdown();
			return 1;
		}

		//process portfolio snapshot
		bool can_action = false;
		if(risk->action() == Action::BUY) {
			can_action = portfolio_protection.can_buy(
				snapshot,
				risk->symbol(),
				signal.close() * risk->amount()
			);
		} else if(risk->action() == Action::SELL) {
			can_action = portfolio_protection.can_sell(
				snapshot,
				risk->symbol(),
				risk->amount()
			);
		}

		if(!can_action) {continue;} //block cant action order
		//else send the risk to the order to place

		
		if(!risk->SerializeToString(&payload)) {
			Debug::error("failed to serialize RiskEvent");
			pipeline_channel.close();
			rpc_client.close();
			Debug::shutdown();
			return 1;
		}
		if(!pipeline_channel.send_message(payload)) {
			Debug::error("failed to send RiskEvent");
			pipeline_channel.close();
			rpc_client.close();
			Debug::shutdown();
			return 1;
		}
	}

	Debug::log("exiting");
	pipeline_channel.close();
	rpc_client.close();
	Debug::shutdown();
	google::protobuf::ShutdownProtobufLibrary();
	return 0;
}
