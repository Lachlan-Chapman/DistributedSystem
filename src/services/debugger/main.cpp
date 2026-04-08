#include "core/socket/socket.hpp"
#include "services/debugger/debug_server.hpp"

int main(int argc, char **argv) {
	DebugServer server(Socket::path(Socket::Kind::Debug));
	server.run();
	return 0;
}