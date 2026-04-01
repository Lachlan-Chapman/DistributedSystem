#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <iostream>
#include <string>

#include <market_event.pb.h>

namespace {
    constexpr int kPort = 5555;
    constexpr const char *kHost = "127.0.0.1";
    
    //send raw byte stream of size length
    bool send_all(int fd, const void *buffer, std::size_t length) {
        const auto *data = static_cast<const char*>(buffer); //take whatever data is passed and make byte arr
        std::size_t total = 0;

        while(total < length) { //total acts as our ptr inside the total arr
            ssize_t n = send(fd, data + total, length - total, 0); //send all the bytes but if a subset is sent then we store how many in n
            if(n <= 0) {return false;} //if n is non 0 it means nothing was sent which is bad
            total += static_cast<std::size_t>(n); //how many bytes have been sent
        }
        return true;
    }
}

int main(int argc, char **argv) {
    GOOGLE_PROTOBUF_VERIFY_VERSION;
    MarketEvent event;
    event.set_symbol("AAPL");
    event.set_price(123.45);
    event.set_timestamp(1710000000);

    std::string payload;
    if(!event.SerializeToString(&payload)) {
        std::cerr << "failed to serailize MarketEvent\n";
        return 1;
    }

    //create bytestream socket on the local network
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if(sock < 0) {
        std::cerr << "socket failed: " << std::strerror(errno) << "\n";
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(kPort);

    //pre much creates an id based on the ip into the addr | says "yo plug me inot the socket on the network 127.0.0.1:5555"
    if(inet_pton(AF_INET, kHost, &addr.sin_addr) <= 0) {
        std::cerr << "inet_pton failed\n";
        close(sock);
        return 1;
    }

    //opens a socket like a file descriptor
    if(connect(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::cerr << "connect failed: " << std::strerror(errno) << "\n";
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

    std::cout << "sent MarketEvent\n";
    close(sock);
    google::protobuf::ShutdownProtobufLibrary();
    return 0;
}