#pragma once

#include "core/market/asset.hpp"

#include <unordered_map>
#include <string>
#include <cstdint>

#include <portfolio_snapshot.pb.h>

class Portfolio {
public:
	Portfolio() = default;
	~Portfolio() = default;

	void set_balance(const std::string_view &asset, double amount);
	double get_balance(const std::string_view &asset) const;
	void adjust_balance(const std::string_view &asset, double amount);
	
	
	PortfolioSnapshot snapshot();
	
	void remove_asset(const std::string_view &asset);
	void clear_inventory();


private:
	std::unordered_map<std::string, double> balances_;
	std::uint64_t sequence_ = 1;
};