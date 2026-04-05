#include <arpa/inet.h>
#include "core/socket/pipeline_channel.hpp"

#include <cerrno>
#include <iostream>
#include <cstring>
#include <string>

#include <market_event.pb.h>

#include "services/market_data/binance_csv_reader.hpp"


struct ReplayConfig {
	std::string csv_path;
	std::string symbol;
	double speed = 0.0; //0.0 = no sleep / max speed
};

int main(int argc, char **argv) {
	if(argc != 3) {
		std::cerr << "Expected 2 args | Recieved " << argc << std::endl;
		return 1;
	}
	const char *csv_path = argv[1];
	const char *downstream_socket_path = argv[2];

	GOOGLE_PROTOBUF_VERIFY_VERSION;
	std::string project_root = PROJECT_ROOT;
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

	PipelineChannel pipeline_channel;
	if(!pipeline_channel.connect_downstream(downstream_socket_path)) {
		std::cerr << "failed to connect to " << downstream_socket_path << "\n";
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
			pipeline_channel.close();
			return 1;
		}

		if(!pipeline_channel.send_message(payload)) {
			std::cerr << "failed to send MarketEvent\n";
			pipeline_channel.close();
			return 1;
		}
	}

	std::cout << "sent MarketEvent over " << downstream_socket_path << "\n";
	pipeline_channel.close();
	google::protobuf::ShutdownProtobufLibrary();
	return 0;
}