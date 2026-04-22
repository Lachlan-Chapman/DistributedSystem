#include "services/risk/portfolio_protection.hpp"

bool PortfolioProtection::can_buy(const PortfolioSnapshot &snapshot, const std::string_view &asset, double notional) const {
	std::string key(asset);
	const auto &balances = snapshot.balances();
	auto iterator = balances.find(key);
	double balance = 0.0;
	if(iterator != balances.end()) {balance = iterator->second;}
	return balance >= notional;
}

bool PortfolioProtection::can_sell(const PortfolioSnapshot& snapshot, const std::string_view &asset, double quantity) const {
	std::string key(asset);
	const auto &balances = snapshot.balances();
	auto iterator = balances.find(key);
	double balance = 0.0;
	if(iterator != balances.end()) {balance = iterator->second;}
	return balance >= quantity;
}