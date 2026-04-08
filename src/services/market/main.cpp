#include <arpa/inet.h>
#include "core/socket/pipeline_channel.hpp"

#include <cerrno>
#include <iostream>
#include <cstring>
#include <string>

#include <market_event.pb.h>

#include "services/market/binance_csv_reader.hpp"
#include "services/debugger/debug_client.hpp"


struct ReplayConfig {
	std::string csv_path;
	std::string symbol;
	double speed = 0.0; //0.0 = no sleep / max speed
};

int main(int argc, char **argv) {
	if(argc != 2) {
		std::cerr << "usage: " << argv[0] << " <csv_path>" << std::endl;
		return 1;
	}
	const char *csv_path = argv[1];
	std::string outbound_path = Socket::path(Socket::Kind::Signal).c_str();

	Debug::init(
		Socket::path(Socket::Kind::Debug).c_str(),
		argv[0]
	);
	Debug::log("test log");

	GOOGLE_PROTOBUF_VERIFY_VERSION;
	ReplayConfig config {
		.csv_path = csv_path,
		.symbol = "BTCUSDT",
		.speed = 0.0
	};


	BinanceCsvReader reader(config.csv_path, config.symbol);
	if(!reader.is_open()) {
		std::cerr << "failed to open csv: " << config.csv_path << "\n";
		return 1;
	}

	auto pipeline_channel = PipelineChannel::create(nullptr, outbound_path.c_str());
	if(!pipeline_channel) {
		std::cerr << "failed to create pipeline channel" << std::endl;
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
			std::cerr << "failed to serailize MarketEvent" << std::endl;
			pipeline_channel->close();
			return 1;
		}

		if(!pipeline_channel->send_message(payload)) {
			std::cerr << "failed to send MarketEvent" << std::endl;;
			pipeline_channel->close();
			return 1;
		}
	}

	std::cout << "sent MarketEvent over " << outbound_path << std::endl;
	pipeline_channel->close();
	google::protobuf::ShutdownProtobufLibrary();
	return 0;
}