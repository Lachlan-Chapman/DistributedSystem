#include <arpa/inet.h>
#include "core/ipc/pipeline/pipeline_channel.hpp"
#include "core/ipc/rpc/rpc.hpp"
#include "services/debugger/debug_client.hpp"
#include "core/time/time.hpp"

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

	std::string upstream_path = Socket::path(Socket::Kind::Strategy).c_str();
	std::string downstream_path = Socket::path(Socket::Kind::Order).c_str();
	PipelineChannel pipeline_channel(upstream_path.c_str(), downstream_path.c_str());

	std::string rpc_path = Socket::path(Socket::Kind::PortfolioRPC);
	RpcClient rpc_client(rpc_path.c_str());

	std::uint64_t sequence = 1;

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
		
		continue;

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
