#include "core/ipc/socket/socket.hpp"

#include <iostream>
#include <string_view>

static bool parse_kind(std::string_view arg, Socket::Kind &kind) {
	if(arg == "debugger") {
		kind = Socket::Kind::Debug;
		return true;
	}
	if(arg == "market") {
		kind = Socket::Kind::Market;
		return true;
	}
	if(arg == "analysis") {
		kind = Socket::Kind::Analysis;
		return true;
	}
	if(arg == "risk") {
		kind = Socket::Kind::Risk;
		return true;
	}
	if(arg == "strategy") {
		kind = Socket::Kind::Strategy;
		return true;
	}
	if(arg == "order") {
		kind = Socket::Kind::Order;
		return true;
	}
	if(arg == "executor") {
		kind = Socket::Kind::Executor;
		return true;
	}
	if(arg == "portfolio") {
		kind = Socket::Kind::Portfolio;
		return true;
	}
	if(arg == "portfolio_rpc") {
		kind = Socket::Kind::PortfolioRPC;
		return true;
	}
	return false;
}

int main(int argc, char **argv) {
	if(argc != 2) {
		std::cerr << "usage: socket_path <kind>\n";
		return 1;
	}

	Socket::Kind kind;
	if(!parse_kind(argv[1], kind)) {
		std::cerr << "unknown socket kind: " << argv[1] << '\n';
		return 1;
	}

	const std::string path = Socket::path(kind);
	if(path.empty()) {
		std::cerr << "failed to resolve socket path | " << argv[1] << "\n";
		return 1;
	}

	std::cout << path << '\n';
	return 0;
}
