#include "services/debugger/debug_client.hpp"
#include "core/ipc/pipeline/pipeline_channel.hpp"
#include "core/ipc/rpc/rpc.hpp"
#include "core/time/time.hpp"

#include "services/portfolio/portfolio.hpp"

#include <poll.h>
#include <csignal>

#include <iostream>
#include <string>
#include <vector>

#include <rpc_request.pb.h>
#include <fill_event.pb.h>
#include <portfolio_snapshot.pb.h>

namespace {
	volatile std::sig_atomic_t g_should_exit = 0;
	void handle_signal(int) {
		g_should_exit = 1;
	}
}


int main(int argc, char **argv) {
	std::signal(SIGINT, handle_signal);
	std::signal(SIGTERM, handle_signal);

	int RETURN_STATUS = 0; //success by default

	GOOGLE_PROTOBUF_VERIFY_VERSION;
	Debug::init(
		argv[0],
		debug_protocol::Area::Pipeline
	);
	Debug::log("starting");

	Portfolio portfolio;
	portfolio.set_balance(AssetCode::USDT, 1250.0);

	std::string upstream_path = Socket::path(Socket::Kind::Portfolio).c_str();
	PipelineChannel pipeline_channel(upstream_path.c_str(), nullptr);

	std::string rpc_path = Socket::path(Socket::Kind::PortfolioRPC);
	RpcServer rpc_server(rpc_path.c_str());

	std::vector<pollfd> pfds;
	pfds.reserve(2);
	
	if(!pipeline_channel.valid()) {
		Debug::error("failed to create pipeline channel");
		RETURN_STATUS = 1;
		goto CLEANUP;
	}
	Debug::log("created pipeline channel");

	if(!rpc_server.valid()) {
		Debug::error("failed to create RPC server");
		RETURN_STATUS = 1;
		goto CLEANUP;
	}
	Debug::log("created RPC server");
	human;

	if(!pipeline_channel.accept_upstream()) {
		Debug::error("failed to accept upstream connection");
		RETURN_STATUS = 1;
		goto CLEANUP;
	}
	pfds.push_back({pipeline_channel.upstream_fd(), POLLIN, 0});
	Debug::log("accepted upstream connection");
	
	if(!rpc_server.accept_client()) {
		Debug::error("failed to accept RPC client");
		RETURN_STATUS = 1;
		goto CLEANUP;
	}
	Debug::log("accepted RPC client");
	pfds.push_back({rpc_server.connection_fd(), POLLIN, 0});

	
	while(!g_should_exit) {
		//poll all FDs
		const int ready = ::poll(pfds.data(), pfds.size(), 200);
		if(ready < 0) {
			if(errno == EINTR) {
				if(g_should_exit) {break;}
				continue;
			}
			Debug::error("poll failed");
			RETURN_STATUS = 1;
			goto CLEANUP;
		}
		if(ready == 0) {
			continue;
		}

		//handle pipeline channel
		auto &pipeline_poll = pfds[0];
		if(pipeline_poll.revents & POLLIN) {
			//take in msg
			auto result = pipeline_channel.recv_message();
			if(result.status == RecvStatus::Eof) {
				Debug::log("EOF reached");
				pipeline_channel.close();
				pipeline_poll.fd = -1;
				pipeline_poll.events = 0;
				pipeline_poll.revents = 0;
				continue;
			}

			if(result.status == RecvStatus::Error) {
				Debug::error("failed to recieve message");
				pipeline_channel.close();
				pipeline_poll.fd = -1;
				pipeline_poll.events = 0;
				pipeline_poll.revents = 0;
				continue;
			}

			FillEvent fill;
			if(!fill.ParseFromString(result.payload)) {
				Debug::error("failed to parse FillEvent");
				pipeline_channel.close();
				pipeline_poll.fd = -1;
				pipeline_poll.events = 0;
				pipeline_poll.revents = 0;
				continue;
			}
			
			//update portfolio
			if(fill.action() == Action::HOLD) {continue;}
			if(fill.action() == Action::BUY) {
				portfolio.adjust_balance(fill.base_asset(), fill.filled_quantity());
				portfolio.adjust_balance(fill.quote_asset(), -fill.quote_quantity());
			}
			if(fill.action() == Action::SELL) {
				portfolio.adjust_balance(fill.base_asset(), -fill.filled_quantity());
				portfolio.adjust_balance(fill.quote_asset(), fill.quote_quantity());
			}
		}

		//handle pipeline fd error
		if(pipeline_poll.revents & (POLLERR | POLLHUP | POLLNVAL)) {
			pipeline_channel.close();
			pipeline_poll.fd = -1;
			pipeline_poll.events = 0;
			pipeline_poll.revents = 0;
		}

		//hanlde RPC
		auto &rpc_poll = pfds[1];
		if(rpc_poll.revents & POLLIN) {
			auto request = rpc_server.recv_request();
			if(request.status == RecvStatus::Eof) {
				Debug::log("rpc EOF reached");
				RETURN_STATUS = 0;
				break;
			}

			if(request.status == RecvStatus::Error) {
				Debug::error("failed to recieve request");
				RETURN_STATUS = 1;
				goto CLEANUP;
			}

			RpcRequest rpc_;
			if(!rpc_.ParseFromString(request.payload)) {
				Debug::error("failed to parse StubEvent");
				RETURN_STATUS = 1;
				goto CLEANUP;
			}

			if(rpc_.procedure() == Procedure::PORTFOLIO_SNAPSHOT) {
				PortfolioSnapshot snapshot = portfolio.snapshot();
				std::string snapshot_payload;
				if(!snapshot.SerializeToString(&snapshot_payload)) {
					Debug::error("failed to serailise PortfolioSnapshot");
					RETURN_STATUS = 1;
					goto CLEANUP;
				}
				if(!rpc_server.send_response(snapshot_payload)) {
					Debug::error("failed to send PortfolioSnapshot");
					RETURN_STATUS = 1;
					goto CLEANUP;
				}
				//Debug::log("sent PortfolioSnapshot");
			} else {
				Debug::warnf("rpc request has no match for [%d]", static_cast<int>(rpc_.procedure()));
			}
		}
		if(rpc_poll.revents & (POLLERR | POLLHUP | POLLNVAL)) {
			RETURN_STATUS = 1;
			goto CLEANUP;
		}

		if(pipeline_poll.fd < 0 && rpc_poll.fd < 0) {
			RETURN_STATUS = 1;
			goto CLEANUP;
		}
	}


	Debug::logf("Portfolio State: %u", Time::now_ms());
	Debug::logf("BTC: %f", portfolio.get_balance(AssetCode::BTC));
	Debug::logf("USDT: %f", portfolio.get_balance(AssetCode::USDT));
	

	CLEANUP:
		Debug::logf("exiting (%d)", RETURN_STATUS);
		pipeline_channel.close();
		rpc_server.close();
		Debug::shutdown();
		google::protobuf::ShutdownProtobufLibrary();
		return RETURN_STATUS;
}
