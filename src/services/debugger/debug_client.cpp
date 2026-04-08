#include "services/debugger/debug_client.hpp"

#include <chrono>
#include <string>

#include <cstdio>
#include <cstdarg>
#include <cstdint>
#include <sys/types.h>
#include <unistd.h>

ClientSocket Debug::socket_{};
bool Debug::initialised_ = false;
std::string Debug::process_name_{};

bool Debug::init(const char *socket_path, const char *process_name) {
	//check empty or non existent paths
	if(socket_path == nullptr || process_name == nullptr) {return false;}
	if(process_name[0] == '\0') {return false;}

	// std::string name(process_name);
	// name.resize( //truncate name to fit size
	// 	std::min(
	// 		name.size(),
	// 		static_cast<std::size_t>(debug_protocol::k_max_process_name_len)
	// 	)
	// );
	std::string name(process_name); //cleaner semantics but also truncates name
	if(name.size() > debug_protocol::k_max_process_name_len) {
		name.resize(debug_protocol::k_max_process_name_len);
	}
	

	if(initialised_) {
		shutdown();
	}

	if(!socket_.connect_to(socket_path)) {
		return false;
	}
	process_name_ = std::move(name);
	initialised_ = true;
	return true;
}

void Debug::shutdown() {
	socket_.close();
	process_name_.clear();
	initialised_ = false;
}

void Debug::log(debug_protocol::Area area, const char *msg) {
	if(msg == nullptr) {return;}
	send_plain(
		msg,
		debug_protocol::Severity::Info,
		area
	);
}

void Debug::log(const char *msg) {
	if(msg == nullptr) {return;}
	send_plain(
		msg,
		debug_protocol::Severity::Info,
		debug_protocol::Area::General
	);
}

void Debug::warn(debug_protocol::Area area, const char *msg) {
	if(msg == nullptr) {return;}
	send_plain(
		msg,
		debug_protocol::Severity::Warn,
		area
	);
}

void Debug::warn(const char *msg) {
	if(msg == nullptr) {return;}
	send_plain(
		msg,
		debug_protocol::Severity::Warn,
		debug_protocol::Area::General
	);
}

void Debug::error(debug_protocol::Area area, const char *msg) {
	if(msg == nullptr) {return;}
	send_plain(
		msg,
		debug_protocol::Severity::Error,
		debug_protocol::Area::General
	);
}

void Debug::error(const char *msg) {
	if(msg == nullptr) {return;}
	send_plain(
		msg,
		debug_protocol::Severity::Error,
		debug_protocol::Area::General
	);
}

void Debug::logf(debug_protocol::Area area, const char *format, ...) {
	if(format == nullptr) {return;}
	va_list args;
	va_start(args, format);
	send_formatted(
		format,
		args,
		debug_protocol::Severity::Info,
		area
	);
	va_end(args);
}

void Debug::logf(const char *format, ...) {
	if(format == nullptr) {return;}
	va_list args;
	va_start(args, format);
	send_formatted(
		format,
		args,
		debug_protocol::Severity::Info,
		debug_protocol::Area::General
	);
	va_end(args);
}

void Debug::warnf(debug_protocol::Area area, const char *format, ...) {
	if(format == nullptr) {return;}
	va_list args;
	va_start(args, format);
	send_formatted(
		format,
		args,
		debug_protocol::Severity::Warn,
		area
	);
	va_end(args);
}

void Debug::warnf(const char *format, ...) {
	if(format == nullptr) {return;}
	va_list args;
	va_start(args, format);
	send_formatted(
		format,
		args,
		debug_protocol::Severity::Warn,
		debug_protocol::Area::General
	);
	va_end(args);
}

void Debug::errorf(debug_protocol::Area area, const char *format, ...) {
	if(format == nullptr) {return;}
	va_list args;
	va_start(args, format);
	send_formatted(
		format,
		args,
		debug_protocol::Severity::Error,
		area
	);
	va_end(args);
}

void Debug::errorf(const char *format, ...) {
	if(format == nullptr) {return;}
	va_list args;
	va_start(args, format);
	send_formatted(
		format,
		args,
		debug_protocol::Severity::Error,
		debug_protocol::Area::General
	);
	va_end(args);
}


void Debug::send_plain(
	const char *msg,
	debug_protocol::Severity severity,
	debug_protocol::Area area
) {
	std::string trimmed(msg);
	if(trimmed.size() > debug_protocol::k_max_message_len) {
		trimmed.resize(debug_protocol::k_max_message_len);
	}

	std::fprintf(
		stderr,
		"[%s] [%s] %s\n",
		debug_protocol::to_string(severity),
		process_name_.c_str(),
		trimmed.c_str()
	);

	if(!initialised_) {return;}
	const auto now = std::chrono::system_clock::now().time_since_epoch();
	const std::uint64_t timestamp_ns = static_cast<std::uint64_t>(
		std::chrono::duration_cast<std::chrono::nanoseconds>(now).count()
	);

	debug_protocol::LogHeader header{};
	header.magic = debug_protocol::k_magic;
	header.version = debug_protocol::k_version;
	header.severity = static_cast<std::uint16_t>(severity);
	header.area = static_cast<std::uint16_t>(area);
	header.reserved = 0;
	header.pid = static_cast<std::uint32_t>(::getpid());
	header.timestamp_ns = timestamp_ns;
	header.process_name_len = static_cast<std::uint32_t>(process_name_.size());
	header.message_len = static_cast<std::uint32_t>(trimmed.size());

	//send header, name, message
	if(socket_.send_all(&header, sizeof(header)) <= 0) {
		return;
	}
	if(header.process_name_len > 0) {
		if(socket_.send_all(process_name_.data(), process_name_.size()) <= 0) {
			return;
		}
	}
	if(header.message_len > 0) {
		if(socket_.send_all(trimmed.data(), trimmed.size()) <= 0) {
			return;
		}
	}
}

void Debug::send_formatted(
	const char *format,
	va_list args,
	debug_protocol::Severity severity,
	debug_protocol::Area area
) {
	if(format == nullptr) {return;}

	char buffer[debug_protocol::k_max_message_len + 1]{};

	va_list args_copy;
	va_copy(args_copy, args);
	const int written = std::vsnprintf(buffer, sizeof(buffer), format, args_copy);
	va_end(args_copy);

	if(written < 0) {return;} //no msg
	send_plain(buffer, severity, area);
}