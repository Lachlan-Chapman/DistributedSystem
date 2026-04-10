#include "core/ipc/rpc/rpc.hpp"

RpcClient::RpcClient(const char *socket_path) {
	if(socket_path == nullptr || socket_path[0] == '\0') {
		return;
	}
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

void RpcClient::close() noexcept {
	socket_.close();
}