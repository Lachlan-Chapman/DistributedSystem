#pragma once
#include "core/ipc/socket/socket.hpp"
#include <string>

class RpcClient {
public:
	RpcClient() = default;
	explicit RpcClient(const char *socket_path);

	bool send_request(const std::string &payload);
	RecvMessageResult recv_response();
	
	bool valid() const; //connected socket exists
	int fd() const;
	
	void close() noexcept; //close fd connection
private:
	ClientSocket socket_{};
};

class RpcServer {
public:
	RpcServer() = default;
	explicit RpcServer(const char *socket_path);

	bool valid() const; //listener socket exist
	bool has_client() const; //accepted client connection exists
	
	int listener_fd() const;
	int connection_fd() const;

	bool accept_client();
	RecvMessageResult recv_request();
	bool send_response(const std::string &payload);

	void close() noexcept; 
private:
	ServerSocket listener_{};
	Socket connection_{};
};
