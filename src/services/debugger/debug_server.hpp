#pragma once

#include <cstddef>
#include <poll.h>
#include <string>
#include <vector>

#include "core/ipc/socket/socket.hpp"
#include "services/debugger/debug_protocol.hpp"

class DebugServer {
public:
	explicit DebugServer(const std::string &socket_path); //setup socket here inline with RAII
	~DebugServer() = default;

	//no copying
	DebugServer(const DebugServer&) = delete;
	DebugServer& operator=(const DebugServer&) = delete;
	DebugServer(DebugServer&&) = delete;
	DebugServer& operator=(DebugServer&&) = delete;

	void run(); //owns main loop

private:
	struct ClientEntry {
		Socket socket;
		pollfd pfd{};
	};

	struct LogMessage {
		debug_protocol::LogHeader header{};
		std::string process_name;
		std::string message;
	};

	ServerSocket server_socket_;
	std::string socket_path_;
	std::vector<ClientEntry> clients_;

	void accept_client();
	bool handle_client(std::size_t index);
	void remove_client(std::size_t index) noexcept;

	static bool recv_log_message(Socket &socket, LogMessage &out);
	static bool valid_header(const debug_protocol::LogHeader &header);

	static bool send_ack(Socket &socket, const debug_protocol::AckHeader &header);

	static const char *severity_to_string(debug_protocol::Severity severity);
	static const char *area_to_string(debug_protocol::Area area);
	static void print_log(const LogMessage &log);
};
