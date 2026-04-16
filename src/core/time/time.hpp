#pragma once

#include <chrono>
#include <cstdint>

class Time {
private:
	using clock = std::chrono::system_clock;
public:
	static std::int64_t to_ms(clock::time_point tp);
	static std::int64_t to_ns(clock::time_point tp);

	static std::int64_t now_ms();
	static std::int64_t now_ns();
};