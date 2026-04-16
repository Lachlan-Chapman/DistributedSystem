#include "core/market/asset.hpp"
std::optional<TradingPair> Asset::from_symbol(const std::string &symbol) {
	if(symbol == Symbols::BTCUSDT.symbol) {
		return Symbols::BTCUSDT;
	}
	if(symbol == Symbols::ETHUSDT.symbol) {
		return Symbols::ETHUSDT;
	}

	return std::nullopt;
}