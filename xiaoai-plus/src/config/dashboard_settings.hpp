#pragma once

#include <nlohmann/json.hpp>

#include "config/config.hpp"

namespace xiaoai_plus::config {

inline constexpr char kDashboardConfig[] = "/data/xiaoai-plus/config.ini";
inline constexpr char kDashboardSettings[] = "/data/xiaoai-plus/web-settings.json";

nlohmann::json DashboardSettings(const Config& cfg);
void ApplyDashboardSettings(Config& cfg, const nlohmann::json& settings);
void LoadDashboardSettings(Config& cfg);
void SaveDashboardSettings(const Config& cfg, const nlohmann::json& settings);

}  // namespace xiaoai_plus::config
