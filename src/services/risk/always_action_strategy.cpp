#include "services/risk/always_action_strategy.hpp"
#include "core/market/asset.hpp"
#include <action.pb.h>
std::optional<RiskEvent> AlwaysAction::on_signal(const SignalEvent &signal) {
	
	if(signal.action() == Action::ACTION_UNSPECIFIED) {
		return std::nullopt;
	}
	RiskEvent risk;
	risk.set_symbol(signal.symbol());
	risk.set_action(signal.action());
	risk.set_reference_price(signal.reference_price());
	risk.set_quantity(0.1); //buy or sell 0.1btc
	return risk;
}