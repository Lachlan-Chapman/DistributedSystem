#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <iostream>
#include <string>

#include <market_event.pb.h>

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
	int server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
	if(server_fd < 0) {
		std::cerr << "socket failed: " << std::strerror(errno) << "\n";
		return 1;
	}

	sockaddr_un addr{};
	addr.sun_family = AF_UNIX;
	strncpy(addr.sun_path, kSocketPath, sizeof(addr.sun_path) - 1);

	
	//create a port on the local netowrk on port 5555
	unlink(kSocketPath);
	if(bind(server_fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
		std::cerr << "bind failed: " << std::strerror(errno) << "\n";
		close(server_fd);
		return 1;
	}

	//see for any data coming in
	if(listen(server_fd, 1) < 0) {
		std::cerr << "listend failed: " << std::strerror(errno) << "\n";
		close(server_fd);
		return 1;
	}

	std::cout << "strategy listening on port " << kSocketPath << "\n";

	//allow the connection from the sender (client) in
	int client_fd = accept(server_fd, nullptr, nullptr);
	if(client_fd < 0) {
		std::cerr << "accept failed: " << std::strerror(errno) << "\n";
		close(server_fd);
		return 1;
	}

	//get data packet prefixed length as uint
	uint32_t net_length = 0;
	if(!recv_all(client_fd, &net_length, sizeof(net_length))) {
		std::cerr << "failed to read message length\n";
		unlink(kSocketPath);
		close(client_fd);
		close(server_fd);
		return 1;
	}

	uint32_t message_length = ntohl(net_length);
	std::string buffer(message_length, '\0');
	//get the actaual data payload not just the meta data
	if(!recv_all(client_fd, buffer.data(), buffer.size())) {
		std::cerr << "failed to read message body\n";
		unlink(kSocketPath);
		close(client_fd);
		close(server_fd);
		return 1;
	}

	MarketEvent event; //interpret the data as the market data safely
	if(!event.ParseFromString(buffer)) {
		std::cerr << "failed to parse MarketEvent\n";
		unlink(kSocketPath);
		close(client_fd);
		close(server_fd);
		return 1;
	}

	std::cout << "Recieved MarketEvent\n";
	std::cout << "Symbol " << event.symbol() << "\n";
	std::cout << "Price " << event.price() << "\n";
	std::cout << "Timestamp " << event.timestamp() << "\n";

	unlink(kSocketPath);
	close(client_fd);
	close(server_fd);
	google::protobuf::ShutdownProtobufLibrary();
	return 0;
}