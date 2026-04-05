#pragma once
#include "core/socket/socket.hpp"

class PipelineChannel {
public:
	//need server socket
	//need client socket (for now just one client connects well make it capable of multi later when we do debugging reporting)
	//need the process socket as a client
	PipelineChannel() noexcept = default;
	~PipelineChannel() noexcept = default;

	bool bind_and_accept(const char *inbound_path);
	bool connect_downstream(const char *outbound_path);

	RecvMessageResult recv_message();
	bool send_message(const std::string &payload);

	void close() noexcept;
private:
	ServerSocket listener_; //socket listening for incoming connection
	Socket upstream_connection_; //data coming in from preceeding processes
	ClientSocket downstream_connection_; //socket sending data to succeeding processes
};