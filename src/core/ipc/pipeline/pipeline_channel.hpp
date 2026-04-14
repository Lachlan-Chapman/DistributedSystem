#pragma once
#include "core/ipc/socket/socket.hpp"

class PipelineChannel {
public:
	enum class Mode {
		None,
		Upstream,
		Downstream,
		Duplex
	};
	PipelineChannel() noexcept = default;
	PipelineChannel(const char *upstream_path, const char *downstream_path) noexcept;
	~PipelineChannel() noexcept = default;

	//stop copying as the sockets arent copy-able
	PipelineChannel(const PipelineChannel&) = delete;
	PipelineChannel& operator=(const PipelineChannel&) = delete;

	//we explicilty specify these so we know that when copying is removed
	PipelineChannel(PipelineChannel&&) noexcept = default;
	PipelineChannel& operator=(PipelineChannel&&) noexcept = default;

	bool bind_and_listen(const char *upstream_path); //creates the server socket
	bool accept_upstream(); //accepts other PipelineConnection clients to this PipelineConnection
	bool connect_downstream(const char *downstream_path); //connects as a client to another PipelineChannel

	bool send_message(const std::string &payload);
	RecvMessageResult recv_message();

	Mode mode() const;
	bool expects_upstream() const;
	bool has_upstream() const;
	bool expects_downstream() const;
	bool has_downstream() const;
	bool valid() const; //listener socket exist

	int upstream_fd() const;
	int downstream_fd() const;

	void close() noexcept;
private:
	Mode mode_ = Mode::None;
	const char *upstream_path_ = nullptr;
	ServerSocket listener_; //socket listening for incoming connection
	Socket upstream_connection_; //data coming in from preceeding processes
	ClientSocket downstream_connection_; //socket sending data to succeeding processes
};
