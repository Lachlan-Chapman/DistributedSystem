#include "services/signal/momentum_strategy.hpp"
#include "services/debugger/debug_client.hpp"
#include <action.pb.h>
std::optional<SignalEvent> MomentumStrategy::on_market(const MarketEvent &event) {
	MomentumStrategy::SymbolState &state = states[event.symbol()];
	
	double close = event.close();
	if(!state.has_last_close) { //set close price of the event
		state.last_close = close;
		state.has_last_close = true;
		return std::nullopt;
	}

	Direction direction = Direction::None;
	if(close > state.last_close) {direction = Direction::Up;} //+delta
	else if(close < state.last_close) {direction = Direction::Down;} //-delta
	else {return std::nullopt;} //flat bar do nothing
	state.last_close = close; //set close state for next loop

	if(direction == state.last_direction) {
		state.streak++;
	} else{
		state.streak = 1;
		state.last_direction = direction;
	}

	Action action = Action::ACTION_UNSPECIFIED;
	if(state.streak >= 3) {
		if(direction == Direction::Up) {action = Action::BUY;}
		else if(direction == Direction::Down) {action = Action::SELL;}
	} else {
		return std::nullopt; //return nothing if streak isnt strong enough
	}

	SignalEvent signal;
	signal.set_venue(event.venue());
	signal.set_symbol(event.symbol());
	signal.set_reference_price(event.close());
	signal.set_action(action);
	Debug::logf(
		"signal %s %s close=%f streak=%d",
		action == Action::BUY ? "BUY" : "SELL",
		event.symbol().c_str(),
		event.close(),
		state.streak
	);
	return signal;
}
