#include "services/debugger/debug_server.hpp"

#include <cerrno>
#include <cstdio>
#include <stdexcept>
#include <vector>

#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

DebugServer::DebugServer(const std::string &socket_path)
: socket_path_(socket_path)
{
	if(socket_path_.empty()) {
		throw std::invalid_argument("debug server: socket path is empty");
	}
	//setup socket
	if(!server_socket_.bind_and_listen(socket_path_.c_str())) {
		throw std::runtime_error("debug server: failed to bind/listen on: " + socket_path_);
	}
}

void DebugServer::run() {
	for(;;) {
		std::vector<pollfd> pfds;
		pfds.reserve(clients_.size() + 1);

		//these are what we will poll for
		pfds.push_back({server_socket_.fd(), POLLIN, 0});
		for(const auto &client : clients_) {
			pfds.push_back({client.socket.fd(), POLLIN, 0});
		}

		const int ready = ::poll(pfds.data(), pfds.size(), -1); //number of fds with events occured
		if(ready < 0) {
			if(errno == EINTR) {continue;}
			throw std::runtime_error("debug server: poll failed");
		}

		if(pfds[0].revents & POLLIN) { //server fd for any POLLIN
			accept_client();
		}

		for(std::size_t i = 0; i < clients_.size();) {
			const short revents = pfds[i+1].revents; //offset over server fd
			if(revents & (POLLERR | POLLHUP | POLLNVAL)) { //any issues fuck the client off
				remove_client(i);
				continue;
			}

			if(revents & POLLIN) { //if we POLLIN then we have a message
				if(!handle_client(i)) {continue;}
			}
			++i;
		}
	}
}

void DebugServer::accept_client() {
	Socket client = server_socket_.accept_client();
	if(!client.valid()) {
		return;
	}

	ClientEntry entry;
	entry.pfd.fd = client.fd();
	entry.pfd.events = POLLIN;
	entry.pfd.revents = 0;
	entry.socket = std::move(client);

	clients_.push_back(std::move(entry));
}

bool DebugServer::handle_client(std::size_t index) {
	LogMessage log;
	if(!recv_log_message(clients_[index].socket, log)) {
		remove_client(index);
		return false;
	}

	print_log(log);
	return true;
}

void DebugServer::remove_client(std::size_t index) noexcept {
	if(index >= clients_.size()) {
		return;
	}

	clients_.erase(clients_.begin() + static_cast<std::ptrdiff_t>(index));
}

bool DebugServer::recv_log_message(Socket &socket, LogMessage &out) {
	if(socket.recv_all(&out.header, sizeof(out.header)) != RecvStatus::Ok) {
		return false;
	}

	if(!valid_header(out.header)) {
		return false;
	}

	out.process_name.resize(out.header.process_name_len);
	out.message.resize(out.header.message_len);

	if(socket.recv_all(out.process_name.data(), out.process_name.size()) != RecvStatus::Ok) {
		return false;
	}

	if(!out.message.empty() && socket.recv_all(out.message.data(), out.message.size()) != RecvStatus::Ok) {
		return false;
	}

	return true;
}

bool DebugServer::valid_header(const debug_protocol::LogHeader &header) {
	if(header.magic != debug_protocol::k_magic) {return false;}
	if(header.version != debug_protocol::k_version) {return false;}
	if(header.process_name_len == 0 || header.process_name_len > debug_protocol::k_max_process_name_len) {return false;}
	if(header.message_len > debug_protocol::k_max_message_len) {return false;}
	return true;
}

void DebugServer::print_log(const LogMessage &log) {
	const auto severity = static_cast<debug_protocol::Severity>(log.header.severity);
	const auto area = static_cast<debug_protocol::Area>(log.header.area);

	std::printf(
		"[%s] [%s] pid=%u process=%.*s message=%.*s\n",
		debug_protocol::to_string(severity),
		debug_protocol::to_string(area),
		log.header.pid,
		static_cast<int>(log.process_name.size()),
		log.process_name.c_str(),
		static_cast<int>(log.message.size()),
		log.message.c_str()
	);
	std::fflush(stdout);
}