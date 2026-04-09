#include "core/ipc/socket/socket.hpp"

#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#include <utility>
#include <cerrno>
#include <cstdlib>

#include <iostream>

std::string Socket::path(Kind kind) {
	const std::string root_dir = runtime_dir();
	if(root_dir.empty()) {return{};}

	const char *local_path = tail(kind);
	if(local_path == nullptr || local_path[0] == '\0') {return{};}
	
	return root_dir + "/" + local_path;
}

std::string Socket::runtime_dir() {
	const char *root = std::getenv("ROOT_DIR");
	if(root == nullptr) {return {};}
	return std::string(root);
}

const char* Socket::tail(Kind kind) {
	switch(kind) {
		case Socket::Kind::Debug: return socket_paths::kDebug;
		case Socket::Kind::Market: return socket_paths::kMarket;
		case Socket::Kind::Signal: return socket_paths::kSignal;
		case Socket::Kind::Risk: return socket_paths::kRisk;
		case Socket::Kind::Order: return socket_paths::kOrder;
		case Socket::Kind::Executor: return socket_paths::kExecutor;
		case Socket::Kind::Portfolio: return socket_paths::kPortfolio;
		case Socket::Kind::PortfolioRPC: return socket_paths::kPortfolioRPC;
		default: return "";
	}
}

Socket::Socket(int fd) noexcept
	: fd_(fd)
{}

Socket::~Socket() noexcept {
	close();
}

Socket::Socket(Socket &&other) noexcept
	: fd_(other.fd_) 
{
	other.fd_ = -1; //take and then ensure the temp value doesnt hold this fd anymore
}

Socket& Socket::operator=(Socket &&other) noexcept {
	if(this != &other) {
		close();
		fd_ = other.fd_;
		other.fd_ = -1;
	}
	return *this;
}

ssize_t Socket::send_all(const void *data, std::size_t size) {
	const char *bytes = static_cast<const char*>(data);
	std::size_t total_sent = 0;

	while(total_sent < size) {
		ssize_t sent = ::send(fd_, bytes + total_sent, size - total_sent, 0);
		if(sent > 0) {
			total_sent += static_cast<std::size_t>(sent);
			continue;
		}

		if(sent < 0 && errno == EINTR) {
			continue;
		}
		return sent;
	}
	return static_cast<ssize_t>(total_sent);
}

bool Socket::send_message(const std::string &payload) {
	//send prefix size
	uint32_t net_length = htonl(static_cast<uint32_t>(payload.size()));
	if(send_all(&net_length, sizeof(net_length)) <= 0) {
		return false;
	}

	//send message
	if(send_all(payload.data(), payload.size()) <= 0) {
		return false;
	}
	return true;
}

ssize_t Socket::recv_some(void *buffer, std::size_t size) {
	return ::recv(fd_, buffer, size, 0);
}

RecvStatus Socket::recv_all(void *buffer, std::size_t size) {
	auto *out = static_cast<char*>(buffer);
	std::size_t total = 0;

	while(total < size) {
		ssize_t byte_count = ::recv(fd_, out + total, size - total, 0);
		if(byte_count > 0) {
			total += static_cast<std::size_t>(byte_count);
			continue;
		}
		if(byte_count == 0) {return RecvStatus::Eof;}
		if(errno == EINTR) {
			continue;
		}
		return RecvStatus::Error;
	}
	return RecvStatus::Ok; //reached here to we musta wrote all data to the buffer
}

RecvMessageResult Socket::recv_message() {
	uint32_t net_length = 0;
	RecvMessageResult result;
	result.status = recv_all(&net_length, sizeof(net_length));
	if(result.status != RecvStatus::Ok) {return result;}

	uint32_t length = ntohl(net_length); //swap endian from network standard to cpu lil endian
	std::string payload(length, '\0');
	result.status = recv_all(payload.data(), payload.size());
	if(result.status != RecvStatus::Ok) {return result;}
	result.payload = payload;
	return result;
}

int Socket::fd() const {return fd_;}
bool Socket::valid() const {return fd_ >= 0;}

void Socket::close() noexcept {
	if(valid()) {
		::close(fd_);
		fd_ = -1;
	}
}

void Socket::reset(int fd) noexcept {
	close();
	fd_ = fd;
}
