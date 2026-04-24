#pragma once
#include <analysis_event.pb.h>
#include <market_event.pb.h>

#include <unordered_map>
#include <optional>

class MomentumStrategy {
private:
	enum class Direction {
		None,
		Up,
		Down
	};

	struct SymbolState {
		double last_close = 0.0;
		bool has_last_close = false;
		Direction last_direction = Direction::None;
		int streak = 0;
	};

	std::unordered_map<std::string, SymbolState> states;

public:
	MomentumStrategy() = default;
	~MomentumStrategy() = default;
	std::optional<AnalysisEvent> on_market(const MarketEvent &event);
};