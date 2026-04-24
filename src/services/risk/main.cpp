#include <arpa/inet.h>
#include "core/ipc/pipeline/pipeline_channel.hpp"
#include "core/ipc/rpc/rpc.hpp"
#include "services/debugger/debug_client.hpp"
#include "core/time/time.hpp"

#include "services/risk/always_action_strategy.hpp"
#include "services/risk/portfolio_protection.hpp"

#include <iostream>

#include <rpc_request.pb.h>
#include <analysis_event.pb.h>
#include <risk_event.pb.h>
#include <portfolio_snapshot.pb.h>


int main(int argc, char **argv) {
	int RETURN_STATUS = 0;

	GOOGLE_PROTOBUF_VERIFY_VERSION;

	Debug::init(argv[0], debug_protocol::Area::Pipeline);
	Debug::log("starting");

	std::string upstream_path = Socket::path(Socket::Kind::Risk).c_str();
	std::string downstream_path = Socket::path(Socket::Kind::Strategy).c_str();
	PipelineChannel pipeline_channel(upstream_path.c_str(), downstream_path.c_str());

	std::string rpc_path = Socket::path(Socket::Kind::PortfolioRPC);
	RpcClient rpc_client(rpc_path.c_str());

	std::uint64_t sequence = 1;
	AlwaysAction always_action;
	PortfolioProtection portfolio_protection;
	
	if(!pipeline_channel.valid()) {
		Debug::errorf("failed to create pipline channel @ %s", downstream_path.c_str());
		RETURN_STATUS = 1;
		goto CLEANUP;
	}
	Debug::log("created pipeline channel");

	if(!rpc_client.valid()) {
		Debug::error("failed to connect to portfolio RPC");
		RETURN_STATUS = 1;
		goto CLEANUP;
	}
	Debug::log("connected portfolio RPC");

	if(!pipeline_channel.accept_upstream()) {
		Debug::errorf("failed to accept upstream connection @ %s", upstream_path.c_str());
		RETURN_STATUS = 1;
		goto CLEANUP;
	}
	Debug::log("accepted upstream connection");

	while(true) {
		auto result = pipeline_channel.recv_message();
		if(result.status == RecvStatus::Eof) {
			Debug::log("pipeline EOF reached");
			RETURN_STATUS = 0;
			goto CLEANUP;
		}

		if(result.status == RecvStatus::Error) {
			Debug::error("failed to recieve message");
			RETURN_STATUS = 1;
			goto CLEANUP;
		}

		AnalysisEvent analysis;
		if(!analysis.ParseFromString(result.payload)) {
			Debug::error("failed to parse AnalysisEvent");
			RETURN_STATUS = 1;
			goto CLEANUP;
		}

		std::optional<RiskEvent> risk = always_action.on_analysis(analysis);
		if(!risk) {continue;} //nothing to risk in this action

		risk->set_sequence(sequence++);
		risk->set_event_time_ms(static_cast<std::uint64_t>(Time::now_ms()));

		//request portfolio snapshot
		RpcRequest snapshot_request;
		snapshot_request.set_caller(argv[0]);
		snapshot_request.set_procedure(Procedure::PORTFOLIO_SNAPSHOT);
		std::string payload;
		if(!snapshot_request.SerializeToString(&payload)) {
			Debug::error("failed to serialize StubEvent");
			RETURN_STATUS = 1;
			goto CLEANUP;
		}
		if(!rpc_client.send_request(payload)) {
			Debug::error("failed to send StubEvent");
			RETURN_STATUS = 1;
			goto CLEANUP;
		}
		//Debug::log("sent rpc rquest");

		RecvMessageResult recv_result = rpc_client.recv_response();
		if(recv_result.status == RecvStatus::Eof) {
			Debug::log("rpc EOF reached");
			RETURN_STATUS = 0;
			goto CLEANUP;
		}
		if(recv_result.status == RecvStatus::Error) {
			Debug::error("failed to recieve PortfolioSnapshot");
			RETURN_STATUS = 1;
			goto CLEANUP;
		}
		
		//convert to PortfolioSnapshot event
		PortfolioSnapshot snapshot;
		if(!snapshot.ParseFromString(recv_result.payload)) {
			Debug::error("failed to parse PortfolioSnapshot");
			RETURN_STATUS = 1;
			goto CLEANUP;
		}
		//Debug::log("recieved PortfolioSnapshot");

		//process portfolio snapshot
		bool can_action = false;
		if(risk->action() == Action::BUY) {
			const double notional = risk->reference_price() * risk->quantity();
			can_action = portfolio_protection.can_buy(snapshot, risk->quote_asset(), notional);
			if(!can_action) {
				Debug::logf(
					"blocked BUY %s need %f %s have %f",
					risk->symbol().c_str(),
					notional,
					risk->quote_asset().c_str(),
					snapshot.balances().contains(risk->quote_asset()) ? snapshot.balances().at(risk->quote_asset()) : 0.0
				);
			}
		} else if(risk->action() == Action::SELL) {
			can_action = portfolio_protection.can_sell(snapshot, risk->base_asset(), risk->quantity());
			if(!can_action) {
				Debug::logf(
					"blocked SELL %s need %f %s have %f",
					risk->symbol().c_str(),
					risk->quantity(),
					risk->base_asset().c_str(),
					snapshot.balances().contains(risk->base_asset()) ? snapshot.balances().at(risk->base_asset()) : 0.0
				);
			}
		}

		if(risk->action() == Action::BUY) {Debug::log("BUY");}
		if(risk->action() == Action::SELL) {Debug::log("SELL");}
		if(!can_action) {continue;} //block 'cant action' order
		//else send the risk to the order to place
		if(!risk->SerializeToString(&payload)) {
			Debug::error("failed to serialize RiskEvent");
			RETURN_STATUS = 1;
			goto CLEANUP;
		}
		if(!pipeline_channel.send_message(payload)) {
			Debug::error("failed to send RiskEvent");
			RETURN_STATUS = 1;
			goto CLEANUP;
		}
	}

	CLEANUP:
		Debug::logf("exiting (%d)", RETURN_STATUS);
		pipeline_channel.close();
		rpc_client.close();
		Debug::shutdown();
		google::protobuf::ShutdownProtobufLibrary();
		return RETURN_STATUS;
}
