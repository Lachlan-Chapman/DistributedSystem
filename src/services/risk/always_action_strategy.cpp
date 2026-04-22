#include "services/risk/always_action_strategy.hpp"
#include "core/market/asset.hpp"
#include <action.pb.h>
std::optional<RiskEvent> AlwaysAction::on_signal(const SignalEvent &signal) {
	if(signal.action() == Action::ACTION_UNSPECIFIED) {
		return std::nullopt;
	}

	RiskEvent risk;
	std::optional<TradingPair> trading_pair = Asset::from_symbol(signal.symbol());
	if(!trading_pair) {return std::nullopt;}
	risk.set_symbol(signal.symbol());
	risk.set_base_asset(trading_pair->base);
	risk.set_quote_asset(trading_pair->quote);

	risk.set_reference_price(signal.reference_price());
	
	risk.set_action(signal.action());
	risk.set_quantity(0.1); //buy or sell 0.1btc
	return risk;
}