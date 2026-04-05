#include <utility>
#include <sstream>
#include <vector>
#include "binance_csv_reader.hpp"
#include "core/market/market_bar.hpp"

BinanceCsvReader::BinanceCsvReader(const std::string &path, std::string symbol) //yeah im not allowing an implicit conversions | imagine BinanceCsvReader reader = "data.csv";
	: file_(path), symbol_(std::move(symbol)) 
	{}

bool BinanceCsvReader::is_open() const {
	return file_.is_open();
}

std::optional<MarketBar> BinanceCsvReader::next() {
	std::string line;
	while(std::getline(file_, line)) {
		if(line.empty()) { continue; }

		std::vector<std::string> fields;
		std::stringstream ss(line); //kinda like an file descriptor as a stream.
		std::string field;
		
		while(std::getline(ss, field, ',')) { //read from the line stream up to the next comma ,
			fields.push_back(field); //add all columns of line
		}

		if(fields.size() < 6) { continue; } //should expect at least 6 fields of data

		try {
			MarketBar bar;
			bar.open_time_ms = std::stoull(fields[0]); //string to unsigned long long
			bar.symbol = symbol_;
			bar.open = std::stod(fields[1]); //convert text csv to double
			bar.high = std::stod(fields[2]);
			bar.low = std::stod(fields[3]);
			bar.close = std::stod(fields[4]);
			bar.volume = std::stod(fields[5]);
			return bar;
		} catch(...) { //catch legit anything that isnt a success
			continue;
		}
	}
	return std::nullopt;
}