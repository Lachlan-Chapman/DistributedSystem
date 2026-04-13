#pragma once
#include <string>
#include <portfolio_snapshot.pb.h>
#include <risk_event.pb.h>
class PortfolioProtection {
private:

public:
	PortfolioProtection() = default;
	~PortfolioProtection() = default;
	bool can_buy(const PortfolioSnapshot& snapshot, const std::string &symbol, double notional) const;
	bool can_sell(const PortfolioSnapshot& snapshot, const std::string& symbol, double quantity) const;
};