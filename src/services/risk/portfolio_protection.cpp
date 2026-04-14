#include "services/risk/portfolio_protection.hpp"

bool PortfolioProtection::can_buy(const PortfolioSnapshot &snapshot, const std::string &symbol, double notional) const {
	const auto &balances = snapshot.balances();
	auto iterator = balances.find(symbol);
	double balance = 0.0;
	if(iterator != balances.end()) {balance = iterator->second;}
	return balance >= notional;
}

bool PortfolioProtection::can_sell(const PortfolioSnapshot& snapshot, const std::string &symbol, double quantity) const {
	const auto &balances = snapshot.balances();
	auto iterator = balances.find(symbol);
	double balance = 0.0;
	if(iterator != balances.end()) {balance = iterator->second;}
	return balance >= quantity;
}