#include "config/dashboard_settings.hpp"

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <fcntl.h>
#include <stdexcept>
#include <sys/stat.h>
#include <unistd.h>

namespace xiaoai_plus::config {
namespace {
using nlohmann::json;

void Check(bool valid) {
  if (!valid) throw std::invalid_argument("invalid dashboard settings");
}
}  // namespace

json DashboardSettings(const Config& cfg) {
  return {{"s32_shift", cfg.wakeup.s32_shift},
          {"playback_gain", cfg.audio.playback_gain},
          {"idle_seconds", cfg.conversation.idle_seconds},
          {"system_role", cfg.realtime.preset.system_role}};
}

void ApplyDashboardSettings(Config& cfg, const json& settings) {
  Check(settings.is_object() && settings.size() == 4);
  const auto& shift = settings.at("s32_shift");
  const auto& idle = settings.at("idle_seconds");
  const auto& gain = settings.at("playback_gain");
  const auto& role = settings.at("system_role");

  Check(shift.is_number_integer() && shift.get<double>() >= 8 && shift.get<double>() <= 16);
  Check(idle.is_number_integer() && idle.get<double>() >= 1 && idle.get<double>() <= 900);
  Check(gain.is_number() && std::isfinite(gain.get<double>()) &&
        gain.get<double>() >= 0.1 && gain.get<double>() <= 3);
  Check(role.is_string() && role.get_ref<const std::string&>().size() <= 1500);
  Check(role.get_ref<const std::string&>().find_first_not_of(" \r\n\t") != std::string::npos);

  cfg.wakeup.s32_shift = shift.get<int>();
  cfg.audio.playback_gain = gain.get<float>();
  cfg.conversation.idle_seconds = idle.get<int>();
  cfg.realtime.preset.system_role = role.get<std::string>();
}

void LoadDashboardSettings(Config& cfg) {
  const int fd = open(kDashboardSettings, O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
  if (fd < 0 && errno == ENOENT) return;
  if (fd < 0) throw std::runtime_error("cannot read dashboard settings");
  struct stat info {};
  char buf[8192];
  const bool secure = fstat(fd, &info) == 0 && S_ISREG(info.st_mode) &&
                      info.st_uid == geteuid() && (info.st_mode & 0777) == 0600;
  const auto count = secure ? read(fd, buf, sizeof(buf)) : -1;
  close(fd);
  Check(count > 0 && count < static_cast<ssize_t>(sizeof(buf)));
  ApplyDashboardSettings(cfg, json::parse(buf, buf + count));
}

void SaveDashboardSettings(const Config& cfg, const json& settings) {
  auto next = cfg;
  ApplyDashboardSettings(next, settings);
  const auto contents = DashboardSettings(next).dump(2) + "\n";
  Check(contents.size() < 8192);
  char temporary[] = "/data/xiaoai-plus/.web-settings.XXXXXX";
  const int fd = mkstemp(temporary);
  if (fd < 0) throw std::runtime_error("cannot create dashboard settings");
  const bool written = fchmod(fd, 0600) == 0 &&
      write(fd, contents.data(), contents.size()) == static_cast<ssize_t>(contents.size()) &&
      fsync(fd) == 0;
  const bool closed = close(fd) == 0;
  if (!written || !closed || rename(temporary, kDashboardSettings) != 0) {
    unlink(temporary);
    throw std::runtime_error("cannot save dashboard settings");
  }
}

}  // namespace xiaoai_plus::config
