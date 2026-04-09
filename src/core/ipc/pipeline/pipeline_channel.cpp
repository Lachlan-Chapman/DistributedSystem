#include "core/ipc/pipeline/pipeline_channel.hpp"

//allowing a source only, destination only or both type of pipeline
std::optional<PipelineChannel> PipelineChannel::create(const char *inbound_path, const char *outbound_path) {
	PipelineChannel pipeline_channel;
	if(!pipeline_channel.bind(inbound_path)) {
		return std::nullopt
	}
	if(inbound_path && !pipeline_channel.bind_and_accept(inbound_path)) {
		return std::nullopt;
	}

	if(outbound_path && !pipeline_channel.connect_downstream(outbound_path)) {
		return std::nullopt;
	}

	return pipeline_channel;
}

bool PipelineChannel::bind_and_accept(const char *inbound_path) {
	if(listener_.bind(inbound_path)) {
		if(listener_.listen(inbound_path)) {
			upstream_connection_ = listener_.accept_client();
			return upstream_connection_.valid();
		}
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
