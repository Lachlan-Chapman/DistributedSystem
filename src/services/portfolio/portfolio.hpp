#pragma once


#include <unordered_map>
#include <string>
#include <cstdint>

#include <portfolio_snapshot.pb.h>

namespace Assets {
	inline constexpr char BTC[] = "BTC";
	inline constexpr char USD[] = "USD";
	inline constexpr char ETH[] = "ETH";

	
};

class Portfolio {
public:
	Portfolio() = default;
	~Portfolio() = default;

	void set_balance(const std::string &asset, double amount);
	double get_balance(const std::string &asset) const;
	void adjust_balance(const std::string &asset, double amount);
	
	
	PortfolioSnapshot snapshot();
	
	void remove_asset(const std::string &asset);
	void clear_inventory();


private:
	std::unordered_map<std::string, double> balances_;
	std::uint64_t sequence_ = 1;
};