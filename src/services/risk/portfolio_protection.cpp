#include "services/risk/portfolio_protection.hpp"

bool PortfolioProtection::can_buy(const PortfolioSnapshot &snapshot, const std::string &symbol, double notional) const {
	return notional > snapshot.balances().at(symbol);
}

bool PortfolioProtection::can_sell(const PortfolioSnapshot& snapshot, const std::string &symbol, double quantity) const {
	return quantity > snapshot.balances().at(symbol);
}