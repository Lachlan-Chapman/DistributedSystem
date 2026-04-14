#include "core/ipc/pipeline/pipeline_channel.hpp"

//allowing a source only, destination only or both type of pipeline
PipelineChannel::PipelineChannel(const char *upstream_path, const char *downstream_path) noexcept
: upstream_path_(upstream_path)
{
	mode_ = upstream_path ? (downstream_path ? Mode::Duplex : Mode::Upstream) : (downstream_path ? Mode::Downstream : Mode::None);
	if(upstream_path && !bind_and_listen(upstream_path)) {
		return;
	}

	if(downstream_path && !connect_downstream(downstream_path)) {
		return;
	}
}

bool PipelineChannel::bind_and_listen(const char *upstream_path) {
	return listener_.bind_and_listen(upstream_path);
}

bool PipelineChannel::accept_upstream() {
	if(upstream_path_ != nullptr) {
		upstream_connection_ = listener_.accept_client(); //handle the client acceptance
		return upstream_connection_.valid();
	}
	return true; //had no path
}

bool PipelineChannel::connect_downstream(const char *downstream_path) {
	return downstream_connection_.connect_to(downstream_path);
}

RecvMessageResult PipelineChannel::recv_message() {
	return upstream_connection_.recv_message();
}

bool PipelineChannel::send_message(const std::string &payload) {
	return downstream_connection_.send_message(payload);
}

PipelineChannel::Mode PipelineChannel::mode() const {return mode_;}

bool PipelineChannel::expects_upstream() const {
	return (mode_ == Mode::Upstream) || (mode_ == Mode::Duplex);
}

bool PipelineChannel::has_upstream() const {
	return upstream_connection_.valid();
}

bool PipelineChannel::expects_downstream() const {
	return (mode_ == Mode::Downstream) || (mode_ == Mode::Duplex);
}

bool PipelineChannel::has_downstream() const {
	return downstream_connection_.valid();
}

bool PipelineChannel::valid() const {
	switch(mode_) {
		case Mode::None: return false;
		case Mode::Upstream: return listener_.valid();
		case Mode::Downstream: return downstream_connection_.valid();
		case Mode::Duplex: return listener_.valid() && downstream_connection_.valid();
	}
	return false;
}

int PipelineChannel::upstream_fd() const {
	return upstream_connection_.fd();
}

int PipelineChannel::downstream_fd() const {
	return downstream_connection_.fd();
}

void PipelineChannel::close() noexcept {
	upstream_connection_.close();
	listener_.close();
	downstream_connection_.close();
}
