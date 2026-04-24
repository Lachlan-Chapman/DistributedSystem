#pragma once


#include <sys/types.h> //for ssize_t, needs signed memory size for error handling
#include <cstddef> //for std::size_t, great for memory sizes
#include <string>

namespace socket_paths {
	inline constexpr char kDebug[] = "var/run/sockets/debugger.sock";
	inline constexpr char kMarket[] = "var/run/sockets/market.sock";
	inline constexpr char kAnalysis[] = "var/run/sockets/analysis.sock";
	inline constexpr char kRisk[] = "var/run/sockets/risk.sock";
	inline constexpr char kStrategy[] = "var/run/sockets/strategy.sock";
	inline constexpr char kOrder[] = "var/run/sockets/order.sock";
	inline constexpr char kExecutor[] = "var/run/sockets/executor.sock";
	inline constexpr char kPortfolio[] = "var/run/sockets/portfolio.sock";
	inline constexpr char kPortfolioRPC[] = "var/run/sockets/portfolio_rpc.sock";
}

enum class RecvStatus {
	Ok,
	Eof,
	Error
};

struct RecvMessageResult {
	RecvStatus status = RecvStatus::Error;
	std::string payload;
};

//`ny processes are client and servers, this is why all socket code within 1 hpp file
class Socket { //instance of a socket connection for 
public:
	enum class Kind { //types of sockets with const paths
		Debug,
		Market,
		Analysis,
		Risk,
		Strategy,
		Order,
		Executor,
		Portfolio,
		PortfolioRPC
	};
	
	static std::string path(Kind kind); //get socket path to a kind of socket

	//any constructors or destructors fail, i wanna kill the process
	Socket() noexcept = default;
	~Socket() noexcept;
	explicit Socket(int fd) noexcept;

	//okay to copy directly but only from rvalues where there is still unqiue fd ownership
	Socket(Socket &&other) noexcept;
	Socket& operator=(Socket &&other) noexcept;

	Socket(const Socket&) = delete; //no copying so each socket has a unique fd ownership
	Socket& operator=(const Socket&) = delete; //again no copying of socket instances

	ssize_t send_all(const void *data, std::size_t size);
	bool send_message(const std::string &payload);
	
	RecvStatus recv_all(void *buffer, std::size_t size);
	RecvMessageResult recv_message();

	int fd() const;
	bool valid() const; //connection fd exists
	
	void close() noexcept; //if closing shits the bed, terminate the process

protected:
	void reset(int fd) noexcept;
	int fd_ = -1; //init with non valid fd

private:
	static std::string runtime_dir();
	static const char* tail(Kind kind);
};

class ClientSocket : public Socket { //since client is 1:1 connection to server per socket, we hold the socket instance within
public:
	ClientSocket() noexcept = default;
	bool connect_to(const char *socket_path); //client socket just needs extended capability to connect
};

class ServerSocket { //since server sockets are 1:many, this is a socket that creates socket connections (returns the simple socket obj)
public:
	ServerSocket() noexcept = default;
	~ServerSocket() noexcept;

	ServerSocket(ServerSocket &&other) noexcept;
	ServerSocket& operator=(ServerSocket &&other) noexcept;

	ServerSocket(const ServerSocket&) = delete;
	ServerSocket& operator=(const ServerSocket&) = delete;

	bool bind_and_listen(const char *socket_path); //create the socket access point
	Socket accept_client(); //accept and create connection to requested connection
	
	bool valid() const; //listening/bound fd exists
	int fd() const;
	
	void close() noexcept;
private:
	int fd_ = -1;
};

