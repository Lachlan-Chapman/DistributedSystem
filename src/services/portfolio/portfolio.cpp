#include "services/portfolio/portfolio.hpp"
#include <chrono>

void Portfolio::set_balance(const std::string_view &asset, double amount) {
	std::string key(asset);
	balances_[key] = amount;
}

double Portfolio::get_balance(const std::string_view &asset) const {
	std::string key(asset);
	auto iterator = balances_.find(key);
	if(iterator == balances_.end()) {
		return 0.0;
	}
	return iterator->second;
}

void Portfolio::adjust_balance(const std::string_view &asset, double amount) {
	std::string key(asset);
	balances_[key] += amount;
}

PortfolioSnapshot Portfolio::snapshot() {
	const auto now = std::chrono::system_clock::now().time_since_epoch();
	PortfolioSnapshot snapshot;
	snapshot.set_sequence(sequence_++);
	snapshot.set_event_time_ms(
		static_cast<std::uint64_t>(
			std::chrono::duration_cast<std::chrono::milliseconds>(now).count()
		)
	);
	auto *balances = snapshot.mutable_balances();
	for(const auto &[asset, amount] : balances_) {
		(*balances)[asset] = amount;
	}

	return snapshot;
}

void Portfolio::remove_asset(const std::string_view &asset) {
	std::string key(asset);
	balances_.erase(key);
}
void Portfolio::clear_inventory() {
	balances_.clear();
}