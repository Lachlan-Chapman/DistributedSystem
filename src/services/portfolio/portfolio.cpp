#include "services/portfolio/portfolio.hpp"
#include <chrono>

void Portfolio::set_balance(const std::string &asset, double amount) {
	balances_[asset] = amount;
}

double Portfolio::get_balance(const std::string &asset) const {
	auto iterator = balances_.find(asset);
	if(iterator == balances_.end()) {
		return 0.0;
	}
	return iterator->second;
}

void Portfolio::adjust_balance(const std::string &asset, double amount) {
	balances_[asset] += amount;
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

void Portfolio::remove_asset(const std::string &asset) {
	balances_.erase(asset);
}
void Portfolio::clear_inventory() {
	balances_.clear();
}