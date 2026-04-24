#include <arpa/inet.h>
#include "core/ipc/pipeline/pipeline_channel.hpp"
#include "services/market/binance_csv_reader.hpp"
#include "services/debugger/debug_client.hpp"
#include "core/market/asset.hpp"
#include "core/time/time.hpp"

#include <cerrno>
#include <iostream>
#include <cstring>
#include <string>

#include <market_event.pb.h>




struct ReplayConfig {
	std::string csv_path;
	TradingPair trading_pair;
	double speed = 0.0; //0.0 = no sleep / max speed
};

int main(int argc, char **argv) {
	GOOGLE_PROTOBUF_VERIFY_VERSION;

	Debug::init(argv[0], debug_protocol::Area::Pipeline);
	Debug::log("starting");

	if(argc != 2) {
		Debug::errorf("usage: %s <csv_path>", argv[0]);
		Debug::shutdown();
		return 1;
	}

	const char *csv_path = argv[1];	
	ReplayConfig config {
		.csv_path = csv_path,
		.trading_pair = Symbols::BTCUSDT,
		.speed = 0.0
	};

	BinanceCsvReader reader(config.csv_path, std::string(config.trading_pair.symbol));
	if(!reader.is_open()) {
		Debug::errorf("failed to open csv: %s", config.csv_path.c_str());
		Debug::shutdown();
		return 1;
	}
	Debug::logf("successfully opened csv : %s", config.csv_path.c_str());

	std::string downstream_path = Socket::path(Socket::Kind::Analysis);
	PipelineChannel pipeline_channel(nullptr, downstream_path.c_str());
	if(!pipeline_channel.valid()) {
		Debug::errorf("failed to create pipline channel @ %s", downstream_path.c_str());
		Debug::shutdown();
		return 1;
	}
	Debug::log("created pipeline channel");

	std::uint64_t sequence = 1;
	while(auto bar = reader.next()) {
		MarketEvent event;
		event.set_sequence(sequence++);
		event.set_event_time_ms(static_cast<std::uint64_t>(Time::now_ms()));
		
		event.set_venue("BINANCE");
		event.set_symbol(bar->symbol);
		
		event.set_open(bar->open);
		event.set_high(bar->high);
		event.set_low(bar->low);
		event.set_close(bar->close);
		event.set_volume(bar->volume);

		std::string payload;
		if(!event.SerializeToString(&payload)) {
			Debug::error("failed to serialize MarketEvent");
			pipeline_channel.close();
			Debug::shutdown();
			return 1;
		}

		if(!pipeline_channel.send_message(payload)) {
			Debug::error("failed to send MarketEvent");
			pipeline_channel.close();
			Debug::shutdown();
			return 1;
		}
	}

	Debug::log("exiting");
	pipeline_channel.close();
	Debug::shutdown();
	google::protobuf::ShutdownProtobufLibrary();
	return 0;
}
