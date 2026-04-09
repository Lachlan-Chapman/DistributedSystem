#include "core/ipc/socket/socket.hpp"

#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <cstring>

bool ClientSocket::connect_to(const char *socket_path) {
	int fd = ::socket(AF_UNIX, SOCK_STREAM, 0);
	if(fd < 0) {return false;}

	sockaddr_un addr{};
	addr.sun_family = AF_UNIX;
	std::strncpy(addr.sun_path, socket_path, sizeof(addr.sun_path) - 1);

	if(::connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
		::close(fd);
		return false;
	}

	close();
	reset(fd);
	return true;
}