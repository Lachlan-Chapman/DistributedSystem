#include <arpa/inet.h>
#include "core/socket/socket.hpp"

#include <cerrno>
#include <iostream>
#include <cstring>
#include <string>

#include <filesystem>

#include <market_event.pb.h>

#include "services/market_data/binance_csv_reader.hpp"


struct ReplayConfig {
	std::string csv_path;
	std::string symbol;
	double speed = 0.0; //0.0 = no sleep / max speed
};

namespace {
	constexpr char kSocketPath[] = "/tmp/trading.sock" ;
}

int main(int argc, char **argv) {
	GOOGLE_PROTOBUF_VERIFY_VERSION;
	std::string project_root = PROJECT_ROOT;
	ReplayConfig config {
		.csv_path = project_root + "/data/binance/BTCUSD-1m-2026-01.csv",
		.symbol = "BTCUSDT",
		.speed = 0.0
	};
	std::cout << "cwd: " << std::filesystem::current_path() << "\n";
	std::cout << "trying: " << config.csv_path << "\n";


	BinanceCsvReader reader(config.csv_path, config.symbol);
	if(!reader.is_open()) {
		std::cerr << "failed to open csv: " << config.csv_path << "\n";
		return 1;
	}

	ClientSocket client;
	if(!client.connect_to(kSocketPath)) {
		std::cerr << "failed to connect to " << kSocketPath << "\n";
		return 1;
	}

	std::uint64_t sequence = 1;
	while(auto bar = reader.next()) {
		MarketEvent event;
		event.set_sequence(sequence++);
		event.set_event_time_ms(bar->open_time_ms);
		event.set_venue("BINANCE");
		event.set_symbol(bar->symbol);
		event.set_open(bar->open);
		event.set_high(bar->high);
		event.set_low(bar->low);
		event.set_close(bar->close);
		event.set_volume(bar->volume);

		std::cout
			<< event.sequence() << " "
			<< event.symbol() << " "
			<< event.close() << "\n";

		std::string payload;
		if(!event.SerializeToString(&payload)) {
			std::cerr << "failed to serailize MarketEvent\n";
			client.close();
			return 1;
		}

		if(!client.send_message(payload)) {
			std::cerr << "failed to send MarketEvent\n";
			client.close();
			return 1;
		}
	}

	std::cout << "sent MarketEvent over " << kSocketPath << "\n";
	client.close();
	google::protobuf::ShutdownProtobufLibrary();
	return 0;
}