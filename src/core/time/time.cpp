#include <core/time/time.hpp>

std::int64_t Time::to_ms(clock::time_point tp) {
	return std::chrono::duration_cast<std::chrono::milliseconds>(
		tp.time_since_epoch()
	).count();
}

std::int64_t Time::to_ns(clock::time_point tp) {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(
		tp.time_since_epoch()
	).count();
}

std::int64_t Time::now_ms() {
	return to_ms(clock::now());
}

std::int64_t Time::now_ns() {
	return to_ns(clock::now());
}