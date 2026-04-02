#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <string>
#include <iostream>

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
	constexpr char kSocketPath[] = "/tmp/trading.sock" ;
	bool recv_all(int fd, void *buffer, std::size_t length) {
		auto *out = static_cast<char*>(buffer); //whatever is stored is as a byte arr, needs to be interpreted externally
		std::size_t total = 0; //ptr inside the recieved arr

		while(total < length) {
			ssize_t n = recv(fd, out + total, length - total, 0); //try and read in all data, but if a subset is read then store how many bytes were read
			if(n <= 0) {return false;}
			total += static_cast<std::size_t>(n);
		}
		return true;
	}
}


int main(int argc, char **argv) {
	GOOGLE_PROTOBUF_VERIFY_VERSION;

	//establish connection with existing market process
	int server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
	if(server_fd < 0) {
		std::cerr << "socket failed: " << std::strerror(errno) << "\n";
		return 1;
	}

	sockaddr_un addr{};
	addr.sun_family = AF_UNIX;
	std::strncpy(addr.sun_path, kSocketPath, sizeof(addr.sun_path) - 1);
	
	unlink(kSocketPath); //ensure the file isnt already opened

	if(bind(server_fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
		std::cerr << "bind failed: " << std::strerror(errno) << "\n";
		close(server_fd);
		return 1;
	}

	//see for any data coming in
	if(listen(server_fd, 1) < 0) {
		std::cerr << "listen failed: " << std::strerror(errno) << "\n";
		unlink(kSocketPath);
		close(server_fd);
		return 1;
	}

	std::cout << "strategy listening on " << kSocketPath << "\n";

	//allow the connection from the sender (client) in
	int client_fd = accept(server_fd, nullptr, nullptr);
	if(client_fd < 0) {
		std::cerr << "accept failed: " << std::strerror(errno) << "\n";
		close(server_fd);
		return 1;
	}


	std::unordered_map<std::string, SymbolState> states;
	while(true) {
		//get data length prefix
		uint32_t net_length = 0;
		if(!recv_all(client_fd, &net_length, sizeof(net_length))) {
			std::cout << "connection closed while reading message length\n";
			break; //if the market process closed
		}

		//get actual message body
		uint32_t message_length = ntohl(net_length); //swap endian from network standard to cpu lil endian
		std::string buffer(message_length, '\0');
		if(!recv_all(client_fd, buffer.data(), buffer.size())) {
			std::cout << "connection closed while reading message body\n";
			break;
		}

		//the actual event data processing
		MarketEvent event;
		if(!event.ParseFromString(buffer)) {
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

	close(client_fd);
	unlink(kSocketPath);
	close(server_fd);
	google::protobuf::ShutdownProtobufLibrary();
	return 0;
}