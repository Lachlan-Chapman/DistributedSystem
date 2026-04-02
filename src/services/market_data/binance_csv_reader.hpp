#pragma once

#include <string>
#include <fstream>
#include <optional>

#include "core/market/market_bar.hpp"

class BinanceCsvReader {
public:
	explicit BinanceCsvReader(const std::string &path, std::string symbol); //yeah im not allowing an implicit conversions | imagine BinanceCsvReader reader = "data.csv";	
	bool is_open() const;
	std::optional<MarketBar> next(); //return type will be {} of {MarketBar} both valid.

private:
	std::ifstream file_;
	std::string symbol_;
};