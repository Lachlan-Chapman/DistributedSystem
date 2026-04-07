#pragma once
#include <cstdint>
#include <cstddef>
namespace debug_protocol {
	constexpr std::uint32_t k_magic = 0x44424731;
	constexpr std::uint16_t k_version = 1;
	constexpr std::uint32_t k_max_message_len = 1024;
	constexpr std::uint32_t k_max_process_name_len = 32;

	enum class Severity : std::uint16_t {
		Info = 1,
		Warn = 2,
		Error = 3,
	};

	enum class Area : std::uint16_t {
		General = 1,
		Market = 2,
		Strategy = 3,
		Risk = 4,
		Order = 5,
		Executor = 6,
		Portfolio = 7
	};

	struct LogHeader {
		std::uint32_t magic;
		std::uint16_t version;
		std::uint16_t severity;
		std::uint16_t area;
		std::uint16_t reserved;
		std::uint32_t pid;
		std::uint64_t timestamp_ns;
		std::uint32_t process_name_len;
		std::uint32_t message_len;	
	};

	inline const char* to_string(debug_protocol::Severity severity) {
		switch(severity) {
			case debug_protocol::Severity::Info: return "INFO";
			case debug_protocol::Severity::Warn: return "WARN";
			case debug_protocol::Severity::Error: return "ERROR";
			default: return "UNKNOWN";
		}
	}

	inline const char* to_string(debug_protocol::Area area) {
		switch(area) {
			case debug_protocol::Area::General: return "GENERAL";
			case debug_protocol::Area::Market: return "MARKET";
			case debug_protocol::Area::Strategy: return "STRATEGY";
			case debug_protocol::Area::Risk: return "RISK";
			case debug_protocol::Area::Order: return "ORDER";
			case debug_protocol::Area::Executor: return "EXECUTOR";
			case debug_protocol::Area::Portfolio: return "PORTFOLIO";
			default: return "UNKNOWN";
		}
	}
}

