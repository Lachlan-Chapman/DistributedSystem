#pragma once
#include "core/ipc/socket/socket.hpp"
#include <optional>

class PipelineChannel {
public:
	//the create static method will follow elision processes construction directly rather than creating temp and copying
	static std::optional<PipelineChannel> create(const char *inbound_path, const char *outbound_path);

	
	PipelineChannel() noexcept = default;
	~PipelineChannel() noexcept = default;

	//stop copying as the sockets arent copy-able
	PipelineChannel(const PipelineChannel&) = delete;
	PipelineChannel& operator=(const PipelineChannel&) = delete;

	//we explicilty specify these so we know that when copying is removed
	PipelineChannel(PipelineChannel&&) noexcept = default;
	PipelineChannel& operator=(PipelineChannel&&) noexcept = default;


	bool bind_and_accept(const char *inbound_path);
	bool connect_downstream(const char *outbound_path);

	bool send_message(const std::string &payload);
	RecvMessageResult recv_message();

	void close() noexcept;
private:
	ServerSocket listener_; //socket listening for incoming connection
	Socket upstream_connection_; //data coming in from preceeding processes
	ClientSocket downstream_connection_; //socket sending data to succeeding processes
};
