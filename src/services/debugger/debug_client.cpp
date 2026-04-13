#include "services/debugger/debug_client.hpp"

#include <iostream>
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
debug_protocol::Area Debug::area_ = debug_protocol::Area::General;
std::uint64_t Debug::next_sequence_ = 1;

bool Debug::init(const char *process_name, debug_protocol::Area area) {
	//check empty or non existent paths
	if(process_name == nullptr || process_name[0] == '\0') {return false;}
	std::string name(process_name); //cleaner semantics but also truncates name
	auto position = name.find_last_of("/\\");
	if(position != std::string::npos) {name = name.substr(position + 1);}
	if(name.size() > debug_protocol::k_max_process_name_len) {
		name.resize(debug_protocol::k_max_process_name_len);
	}
	

	if(initialised_) {
		shutdown();
	}

	std::string socket_path = Socket::path(Socket::Kind::Debug);
	if(!socket_.connect_to(socket_path.c_str())) {
		return false;
	}
	process_name_ = std::move(name);
	area_ = area;
	initialised_ = true;
	std::cout << "Debug Client: Initialised" << std::endl;
	return true;
}

void Debug::shutdown() {
	socket_.close();
	process_name_.clear();
	initialised_ = false;
	std::cout << "Debug Client: Shutdown" << std::endl;
	
}

void Debug::log(const char *msg) {
	if(msg == nullptr) {return;}
	send_plain(
		msg,
		debug_protocol::Severity::Info
	);
}

void Debug::warn(const char *msg) {
	if(msg == nullptr) {return;}
	send_plain(
		msg,
		debug_protocol::Severity::Warn
	);
}

void Debug::error(const char *msg) {
	if(msg == nullptr) {return;}
	send_plain(
		msg,
		debug_protocol::Severity::Error
	);
}

void Debug::logf(const char *format, ...) {
	if(format == nullptr) {return;}
	va_list args;
	va_start(args, format);
	send_formatted(
		format,
		args,
		debug_protocol::Severity::Info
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
		debug_protocol::Severity::Warn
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
		debug_protocol::Severity::Error
	);
	va_end(args);
}

bool Debug::recv_ack(debug_protocol::AckHeader &out) {
	if(socket_.recv_all(&out, sizeof(out)) != RecvStatus::Ok) {
		std::cerr << "failed to recieve ack header" << std::endl;
		return false;
	}

	return true;
}

void Debug::send_plain(
	const char *msg,
	debug_protocol::Severity severity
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

	debug_protocol::LogHeader log_header{};
	log_header.sequence = next_sequence_++;
	log_header.magic = debug_protocol::k_magic;
	log_header.version = debug_protocol::k_version;
	log_header.severity = static_cast<std::uint16_t>(severity);
	log_header.area = static_cast<std::uint16_t>(area_);
	log_header.reserved = 0;
	log_header.pid = static_cast<std::uint32_t>(::getpid());
	log_header.timestamp_ns = timestamp_ns;
	log_header.process_name_len = static_cast<std::uint32_t>(process_name_.size());
	log_header.message_len = static_cast<std::uint32_t>(trimmed.size());

	//send log_header, name, message
	if(socket_.send_all(&log_header, sizeof(log_header)) <= 0) {
		return;
	}
	if(log_header.process_name_len > 0) {
		if(socket_.send_all(process_name_.data(), process_name_.size()) <= 0) {
			return;
		}
	}
	if(log_header.message_len > 0) {
		if(socket_.send_all(trimmed.data(), trimmed.size()) <= 0) {
			return;
		}
	}

	//after sending now we wait for ack and verify the sequence we sent is the sequence we get back
	debug_protocol::AckHeader ack_header;
	if(!recv_ack(ack_header)) {
		std::cerr << "failed to recieve ack" << std::endl;
		return;
	}
	if(ack_header.sequence == log_header.sequence) {
		//std::cerr << "validation suceeded: (" << ack_header.sequence << ", " << log_header.sequence << ")";
	} else {
		std::cerr << "validation failed: (" << ack_header.sequence << ", " << log_header.sequence << ")";
	}

}

void Debug::send_formatted(
	const char *format,
	va_list args,
	debug_protocol::Severity severity
) {
	if(format == nullptr) {return;}

	char buffer[debug_protocol::k_max_message_len + 1]{};

	va_list args_copy;
	va_copy(args_copy, args);
	const int written = std::vsnprintf(buffer, sizeof(buffer), format, args_copy);
	va_end(args_copy);

	if(written < 0) {return;} //no msg
	send_plain(buffer, severity);
}
