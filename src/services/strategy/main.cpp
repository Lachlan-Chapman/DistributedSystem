#include <arpa/inet.h>
#include "core/socket/pipeline_channel.hpp"

#include <iostream>
#include <cerrno>
#include <cstring>
#include <string>
#include <unordered_map>

#include <market_event.pb.h>
#include <signal_event.pb.h>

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


int main(int argc, char **argv) {
	if(argc != 3) {
		std::cerr << "Expected 2 args | Recieved " << argc << std::endl;
		return 1;
	}
	const char *upstream_socket_path = argv[1];
	const char *downstream_socket_path = argv[2];

	GOOGLE_PROTOBUF_VERIFY_VERSION;

	PipelineChannel pipeline_channel;
	
	if(!pipeline_channel.bind_and_accept(upstream_socket_path)) {
		std::cerr << "failed to bind/listen on " << upstream_socket_path << std::endl;
		pipeline_channel.close();
		return 1;
	} else {
		std::cout << "listening on " << upstream_socket_path << "\n";
	}

	if(!pipeline_channel.connect_downstream(downstream_socket_path)) {
		std::cerr << "failed to connect to " << downstream_socket_path << std::endl;
		pipeline_channel.close();
		return 1;
	} else {
		std::cout << "sending on " << downstream_socket_path << "\n";
	}

	std::unordered_map<std::string, SymbolState> states;
	std::uint64_t sequence = 1;
	while(true) {
		//get data length prefix
		auto result = pipeline_channel.recv_message();

		if(result.status == RecvStatus::Eof) {
			std::cout << "End of file reached\n";
			break;
		}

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

		SignalEvent_Action action = SignalEvent_Action::SignalEvent_Action_ACTION_UNSPECIFIED;
		if(state.streak >= 3) {
			if(direction == Direction::Up) {action = SignalEvent_Action::SignalEvent_Action_BUY;}
			else if(direction == Direction::Down) {action = SignalEvent_Action::SignalEvent_Action_SELL;}
		}

		state.last_close = close;
		SignalEvent signal;
		signal.set_sequence(sequence++);
		signal.set_event_time_ms(event.event_time_ms());
		signal.set_symbol(event.symbol());
		signal.set_action(action);
		signal.set_close(event.close());
		signal.set_streak(state.streak);

		std::string payload;
		if(!signal.SerializeToString(&payload)) {
			std::cerr << "failed to serialize SignalEvent\n";
			pipeline_channel.close();
			return 1;
		}
		if(action != SignalEvent_Action::SignalEvent_Action_ACTION_UNSPECIFIED) {
			if(!pipeline_channel.send_message(payload)) {
				std::cerr << "failed to send SignalEvent\n";
				pipeline_channel.close();
				return 1;
			}
		}
	}
	std::cout << "strategy exiting" << std::endl;
	pipeline_channel.close();
	google::protobuf::ShutdownProtobufLibrary();
	return 0;
}
