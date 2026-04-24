#pragma once
#include <optional>

#include <analysis_event.pb.h>
#include <risk_event.pb.h>


class AlwaysAction {

public:
	AlwaysAction() = default;
	~AlwaysAction() = default;
	std::optional<RiskEvent> on_analysis(const AnalysisEvent &analysis);
};
