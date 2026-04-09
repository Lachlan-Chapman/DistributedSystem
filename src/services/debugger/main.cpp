#include "core/ipc/socket/socket.hpp"
#include "services/debugger/debug_server.hpp"

#include <iostream>
int main(int argc, char **argv) {
	std::cout << "Debug Server Starting" << std::endl;
	DebugServer server(Socket::path(Socket::Kind::Debug));
	std::cout << "Debug Server Started" << std::endl;
	server.run();
	return 0;
}
