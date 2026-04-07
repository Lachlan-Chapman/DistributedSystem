#pragma once
#include <cstdarg>
#include "debug_protocol.hpp"

class Debug {
public:
	static bool init(const char *socket_path, const char *process_name);
	static void shutdown();

	static void log(const char *msg);
	static void warn(const char *msg);
	static void error(const char *msg);

	static void logf(const char *format, ...);
	static void warnf(const char *format, ...);
	static void errorf(const char *format, ...);

private:
	static int socket_fd_;
	static bool initialised_;
	static char process_name_[debug_protocol::k_max_process_name_len];

	static void send_plan(
		debug_protocol::Severity severity = debug_protocol::Severity::Info,
		debug_protocol::Area area = debug_protocol::Area::General,
		const char *msg
	);
	static void send_formatted(
		debug_protocol::Severity severity = debug_protocol::Severity::Info,
		debug_protocol::Area area = debug_protocol::Area::General,
		const char *format,
		va_list args
	);
};