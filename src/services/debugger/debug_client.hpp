#pragma once
#include "debug_protocol.hpp"
#include "core/socket/socket.hpp"
#include <cstdarg>
#include <string>

class Debug {
public:
	static bool init(const char *socket_path, const char *process_name); //init statically for entire mem space
	static void shutdown(); //close down link to socket

	//simple messages
	static void log(debug_protocol:: Area area, const char *msg);
	static void log(const char *msg);
	static void warn(debug_protocol:: Area area, const char *msg);
	static void warn(const char *msg);
	static void error(debug_protocol:: Area area, const char *msg);
	static void error(const char *msg);

	//formated messages
	static void logf(debug_protocol::Area area, const char *format, ...);
	static void logf(const char *format, ...);
	static void warnf(debug_protocol::Area area, const char *format, ...);
	static void warnf(const char *format, ...);
	static void errorf(debug_protocol::Area area, const char *format, ...);
	static void errorf(const char *format, ...);

private:
	static ClientSocket socket_;
	static bool initialised_;
	static std::string process_name_;

	static void send_plain( //simple message no need to pre process
		debug_protocol::Severity severity = debug_protocol::Severity::Info,
		debug_protocol::Area area = debug_protocol::Area::General,
		const char *message
	);
	static void send_formatted( //formatted message need processing
		debug_protocol::Severity severity = debug_protocol::Severity::Info,
		debug_protocol::Area area = debug_protocol::Area::General,
		const char *format,
		va_list args
	);
};