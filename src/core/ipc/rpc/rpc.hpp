#pragma once
#include "core/ipc/socket/socket.hpp"
#include <optional>
#include <string>

class RpcClient {
public:
	static std::optional<RpcClient> create(const char *socket_path);

	RpcClient() = default;
	explicit RpcClient(const char *socket_path);
	
	bool valid() const;
	int fd() const;
	
	bool send_request(const std::string &payload);
	RecvMessageResult recv_response();


	void shutdown() noexcept;
private:
	ClientSocket socket_{};
};

class RpcServer {
public:
	static std::optional<RpcServer> create(const char *socket_path);

	RpcServer() = default;
	explicit RpcServer(const char *socket_path);

	bool valid() const;
	bool has_client() const;
	int listener_fd() const;
	int connection_fd() const;

	bool accept_client();
	RecvMessageResult recv_request();
	bool send_response(const std::string &payload);

	void shutdown() noexcept;
private:
	ServerSocket listener_{};
	Socket connection_{};
};
