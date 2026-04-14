#pragma once
#include <optional>

#include <signal_event.pb.h>
#include <risk_event.pb.h>


class AlwaysAction {

public:
	AlwaysAction() = default;
	~AlwaysAction() = default;
	std::optional<RiskEvent> on_signal(const SignalEvent &signal);
};