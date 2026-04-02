#pragma once

#include <cstdint>
#include <string>

struct MarketBar {
	std::uint64_t open_time_ms {};
	std::string symbol;
	double open {};
	double high {};
	double low {};
	double close {};
	double volume {};
};
