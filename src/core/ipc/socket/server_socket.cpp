#include "core/ipc/socket/socket.hpp"

#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <cstring>

ServerSocket::~ServerSocket() noexcept {
	close();
}

ServerSocket::ServerSocket(ServerSocket &&other) noexcept
	: fd_(other.fd_)
{
	other.fd_ = -1;
}

ServerSocket& ServerSocket::operator=(ServerSocket &&other) noexcept {
	if(this != &other) {
		close();
		fd_ = other.fd_;
		other.fd_ = -1;
	}
	return *this;
}

bool ServerSocket::bind(const char *socket_path) {
	fd_ = ::socket(AF_UNIX, SOCK_STREAM, 0);
	if(fd_ < 0) {return false;}

	sockaddr_un addr{};
	addr.sun_family = AF_UNIX;
	//make sure socket path len isnt too long. shouldnt be >~ 100 bytes
	if(std::strlen(socket_path) >= sizeof(addr.sun_path)) {
		close();
		return false;
	}

	std::memcpy(addr.sun_path, socket_path, std::strlen(socket_path) + 1);

	::unlink(socket_path);

	if(::bind(fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
		close();
		return false;
	}
	return true;
}

bool ServerSocket::listen(const char *socket_path) {
	if(::listen(fd_, 16) < 0) {
		close();
		::unlink(socket_path);
		return false;
	}
	return true;
}

Socket ServerSocket::accept_client() {
	int client_fd = ::accept(fd_, nullptr, nullptr);
	if(client_fd < 0) {
		return Socket{};
	}
	return Socket(client_fd);
}

void ServerSocket::close() noexcept {
	if(valid()) {
		::close(fd_);
		fd_ = -1;
	}
}

bool ServerSocket::valid() const {return fd_ >= 0;}

int ServerSocket::fd() const {return fd_;}
