#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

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
	//send raw byte stream of size length
	bool send_all(int fd, const void *buffer, std::size_t length) {
		const auto *data = static_cast<const char*>(buffer); //take whatever data is passed and make byte arr
		std::size_t total = 0;

		while(total < length) { //total acts as our ptr inside the total arr
			ssize_t n = send(fd, data + total, length - total, 0); //send all the bytes but if a subset is sent then we store how many in n
			if(n <= 0) {return false;} //when n <= 0 means the send failed or the connection closed
			total += static_cast<std::size_t>(n); //how many bytes have been sent
		}
		return true;
	}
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

	//establish socket
	int sock = socket(AF_UNIX, SOCK_STREAM, 0);
	if(sock < 0) {
		std::cerr << "socket failed: " << std::strerror(errno) << "\n";
		return 1;
	}

	sockaddr_un addr{};
	addr.sun_family = AF_UNIX;
	std::strncpy(addr.sun_path, kSocketPath, sizeof(addr.sun_path) - 1);

	//opens a socket like a file descriptor
	socklen_t address_length = static_cast<socklen_t>(sizeof(addr));
	if(connect(sock, reinterpret_cast<sockaddr*>(&addr), address_length) < 0) {
		std::cerr << "connect failed: " << std::strerror(errno) << "\n";
		close(sock);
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
			close(sock);
			return 1;
		}

		//how big is our market event struct | send the size as the prefix
		uint32_t net_length = htonl(static_cast<uint32_t>(payload.size())); //need htonl to make it the right endian (big endian for network is common)
		if(!send_all(sock, &net_length, sizeof(net_length))) {
			std::cerr << "failed to send message length\n";
			close(sock);
			return 1;
		}

		//now send the actual struct data not just the size
		if(!send_all(sock, payload.data(), payload.size())) {
			std::cerr << "failed to send message payload\n";
			close(sock);
			return 1;
		}
	}

	std::cout << "sent MarketEvent over " << kSocketPath << "\n";
	close(sock);
	google::protobuf::ShutdownProtobufLibrary();
	return 0;
}