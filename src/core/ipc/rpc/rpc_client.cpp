#include "core/ipc/rpc/rpc.hpp"

std::optional<RpcClient> RpcClient::create(const char *socket_path) {
	RpcClient client;
	if(socket_path == nullptr || socket_path[0] == '\0') {
		return std::nullopt;
	}

	if(!client.socket_.connect_to(socket_path)) {
		return std::nullopt;
	}
	return client;
}

//create connection to server
RpcClient::RpcClient(const char *socket_path) {
	socket_.connect_to(socket_path);
}

bool RpcClient::valid() const {
	return socket_.valid();
}

int RpcClient::fd() const {
	return socket_.fd();
}

bool RpcClient::send_request(const std::string &payload) {
	return socket_.send_message(payload);
}

RecvMessageResult RpcClient::recv_response() {
	return socket_.recv_message();
}

void RpcClient::shutdown() noexcept {
	socket_.close();
}