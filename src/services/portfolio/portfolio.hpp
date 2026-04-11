#pragma once
#include <unordered_map>
#include <string>
#include <cstdint>

namespace Assets {
	inline constexpr char BTC[] = "BTC";
	inline constexpr char USD[] = "USD";
	inline constexpr char ETH[] = "ETH";

	
};

class Portfolio {
public:
	struct Snapshot {
		std::uint64_t timestamp_ms;
		std::unordered_map<std::string, double> balances;
	};

	enum class Asset {
		BTC,
		ETH,
		USD
	};

	Portfolio() = default;
	~Portfolio() = default;

	void set_balance(const std::string &asset, double amount);
	double get_balance(const std::string &asset) const;
	void adjust_balance(const std::string &asset, double amount);
	
	
	Snapshot snapshot() const;
	
	void remove_asset(const std::string &asset);
	void clear_inventory();


private:
	std::unordered_map<std::string, double> balances_;

};