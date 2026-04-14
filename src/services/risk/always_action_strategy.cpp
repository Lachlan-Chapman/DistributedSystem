#include "services/risk/always_action_strategy.hpp"
#include <action.pb.h>
std::optional<RiskEvent> AlwaysAction::on_signal(const SignalEvent &signal) {
	
	if(signal.action() == Action::ACTION_UNSPECIFIED) {
		return std::nullopt;
	}
	RiskEvent risk;
	risk.set_symbol(signal.symbol());
	risk.set_action(signal.action());
	if(signal.action() == Action::BUY) {risk.set_amount(100.0);}
	if(signal.action() == Action::SELL) {risk.set_amount(0.1);}
	return risk;
}