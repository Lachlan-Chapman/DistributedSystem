#pragma once
#include "debug_protocol.hpp"
#include "core/ipc/socket/socket.hpp"
#include <cstdarg>
#include <string>

class Debug {
public:
	static bool init(const char *process_name, debug_protocol::Area area); //init statically for entire mem space
	static void shutdown(); //close down link to socket

	//simple messages
	static void log(const char *msg);
	static void warn(const char *msg);
	static void error(const char *msg);

	//formated messages
	static void logf(const char *format, ...);
	static void warnf(const char *format, ...);
	static void errorf(const char *format, ...);

	

private:
	static ClientSocket socket_;
	static bool initialised_;
	static std::string process_name_;
	static debug_protocol::Area area_;

	static std::uint64_t next_sequence_;

	static bool recv_ack(debug_protocol::AckHeader &out);

	static void send_plain( //simple message no need to pre process
		const char *msg,
		debug_protocol::Severity severity = debug_protocol::Severity::Info
	);
	static void send_formatted( //formatted message need processing
		const char *format,
		va_list args,
		debug_protocol::Severity severity = debug_protocol::Severity::Info
	);
};
