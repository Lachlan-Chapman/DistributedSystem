#pragma once
#include <cstdint>
#include <cstddef>
namespace debug_protocol {
constexpr uint32_t k_magic = 0x44424731;
constexpr uint16_t k_version = 1;
constexpr uint32_t k_max_message_len = 1024;
constexpr uint32_t k_max_process_name_len = 32;

enum class Severity : uint16_t {
	Info = 1,
	Warn = 2,
	Error = 3,
};

enum class Area : uint16_t {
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
}