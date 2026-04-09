#include "core/ipc/rpc/rpc.hpp"

std::optional<RpcServer> RpcServer::create(const char *socket_path) {
	RpcServer server;
	if(socket_path == nullptr || socket_path[0] == '\0') {
		return std::nullopt;
	}

	if(!server.listener_.bind(socket_path)) {
		return std::nullopt;
	}

	return server;
}

bool RpcServer::valid() const {
	return listener_.valid();
}

bool RpcServer::has_client() const {
	return connection_.valid();
}

int RpcServer::listener_fd() const {
	return listener_.fd();
}

int RpcServer::connection_fd() const {
	return connection_.fd();
}

bool RpcServer::accept_client() {
	connection_ = listener_.accept_client();
	return connection_.valid();
}

RecvMessageResult RpcServer::recv_request() {
	if(!connection_.valid()) {
		return RecvMessageResult{.status = RecvStatus::Error};
	}
	return connection_.recv_message();
}

bool RpcServer::send_response(const std::string &payload) {
	if(!connection_.valid()) {
		return false;
	}
	return connection_.send_message(payload);
}

void RpcServer::shutdown() noexcept {
	connection_.close();
	listener_.close();
}
