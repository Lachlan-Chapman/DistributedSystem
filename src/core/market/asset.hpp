#pragma once
#include <string>
#include <optional>

struct TradingPair {
	std::string_view symbol;
	std::string_view base;
	std::string_view quote;
};

struct AssetCode {
	static inline constexpr std::string_view BTC = "BTC";
	static inline constexpr std::string_view ETH = "ETH";
	static inline constexpr std::string_view USDT = "USDT";
};

struct Symbols {
	static inline constexpr TradingPair BTCUSDT{
		"BTCUSDT",
		AssetCode::BTC,
		AssetCode::USDT
	};
	static inline constexpr TradingPair ETHUSDT{
		"ETHUSDT",
		AssetCode::ETH,
		AssetCode::USDT
	};
};

class Asset {
public:
	static std::optional<TradingPair> from_symbol(const std::string &symbol);
};