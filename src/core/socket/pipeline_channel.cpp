#include "core/socket/pipeline_channel.hpp"

bool PipelineChannel::bind_and_accept(const char *inbound_path) {
	if(listener_.bind_and_listen(inbound_path)) {
		upstream_connection_ = listener_.accept_client();
		return upstream_connection_.valid();
	}
	return false;
}

bool PipelineChannel::connect_downstream(const char *outbound_path) {
	return downstream_connection_.connect_to(outbound_path);
}

RecvMessageResult PipelineChannel::recv_message() {
	return upstream_connection_.recv_message();
}

bool PipelineChannel::send_message(const std::string &payload) {
	return downstream_connection_.send_message(payload);
}

void PipelineChannel::close() noexcept {
	upstream_connection_.close();
	listener_.close();
	downstream_connection_.close();
}