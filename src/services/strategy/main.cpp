#include <arpa/inet.h>
#include "core/socket/socket.hpp"

#include <cerrno>
#include <cstring>
#include <iostream>
#include <string>
#include <unordered_map>
#include <unistd.h>

#include <market_event.pb.h>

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

namespace {
	constexpr char kSocketPath[] = "/tmp/trading.sock";
}


int main(int argc, char **argv) {
	GOOGLE_PROTOBUF_VERIFY_VERSION;

	ServerSocket server;
	if(!server.bind_and_listen(kSocketPath)) {
		return 1;
	}

	Socket client = server.accept_client();
	if(!client.valid()) {
		return 1;
	}

	std::unordered_map<std::string, SymbolState> states;
	while(true) {
		//get data length prefix
		auto result = client.recv_message();
		if(result.status == RecvStatus::Error) {
			std::cerr << "failed to receive message\n";
			break;
		}

		//the actual event data processing
		MarketEvent event;
		if(!event.ParseFromString(result.payload)) {
			std::cerr << "failed to parse MarketEvent\n";
			break;
		}

		auto &state = states[event.symbol()];
		double close = event.close();
		if(!state.has_last_close) {
			state.last_close = close;
			state.has_last_close = true;
			continue;
		}

		Direction direction = Direction::None;
		if(close > state.last_close) {direction = Direction::Up;}
		else if(close < state.last_close) {direction = Direction::Down;}

		if(direction == state.last_direction) {state.streak++;}
		else{
			state.streak = 1;
			state.last_direction = direction;
		}

		if(state.streak >= 3) {
			if(direction == Direction::Up) {std::cout << "BUY " << event.symbol() << "\n";}
			else if(direction == Direction::Down) {std::cout << "SELL " << event.symbol() << "\n";}
		}

		state.last_close = close;
		// std::cout
		// 	<< "seq=" << event.sequence()
		// 	<< " venue=" << event.venue()
		// 	<< " symbol=" << event.symbol()
		// 	<< " t=" << event.event_time_ms()
		// 	<< " o=" << event.open()
		// 	<< " h=" << event.high()
		// 	<< " l=" << event.low()
		// 	<< " c=" << event.close()
		// 	<< " v=" << event.volume()
		// 	<< "\n";

	}
	google::protobuf::ShutdownProtobufLibrary();
	return 0;
}
