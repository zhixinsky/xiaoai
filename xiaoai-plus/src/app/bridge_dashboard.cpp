#include "app/app.hpp"
#include "app/bridge_dashboard_page.hpp"

#include <arpa/inet.h>
#include <ctime>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <ixwebsocket/IXHttpServer.h>
#include <openssl/crypto.h>
#include <openssl/evp.h>

#include "common/log.hpp"
#include "config/dashboard_settings.hpp"
#include "realtime/daily_usage.hpp"

namespace xiaoai_plus::app {
namespace {
auto kLog = GetLogger("dashboard");
constexpr int kDashboardPort = 7088;

std::string ReadAuthorization() {
  const int fd = open("/data/xiaoai-plus/web-password", O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK);
  if (fd < 0) return {};
  struct stat info {};
  char password[129];
  const bool is_private = fstat(fd, &info) == 0 && S_ISREG(info.st_mode) &&
                          info.st_uid == geteuid() && (info.st_mode & 0777) == 0600;
  const auto size = is_private ? read(fd, password, sizeof(password)) : -1;
  close(fd);
  if (size < 12 || size >= static_cast<ssize_t>(sizeof(password))) return {};
  std::string secret(password, size);
  if (secret.back() == '\n') secret.pop_back();
  if (secret.size() < 12 || secret.find_first_of("\r\n") != std::string::npos) return {};
  const std::string credentials = "admin:" + secret;
  unsigned char encoded[4 * ((sizeof(password) + 6 + 2) / 3) + 1]{};
  const int n = EVP_EncodeBlock(encoded, reinterpret_cast<const unsigned char*>(credentials.data()),
                                static_cast<int>(credentials.size()));
  return "Basic " + std::string(reinterpret_cast<const char*>(encoded), n);
}
}  // namespace

void App::RecordDashboardMessage(bool from_user, const std::string& text) {
  if (!dashboard_history_enabled_.load() ||
      text.find_first_not_of(" \r\n\t") == std::string::npos) return;
  constexpr size_t kHistorySize = 60;
  constexpr size_t kMessageBytes = 6000;
  size_t length = text.size();
  if (length > kMessageBytes) {
    length = kMessageBytes;
    while (length > 0 && (static_cast<unsigned char>(text[length]) & 0xc0) == 0x80) --length;
  }
  std::lock_guard<std::mutex> lock(dashboard_history_mu_);
  if (dashboard_history_.size() == kHistorySize) dashboard_history_.pop_front();
  dashboard_history_.push_back({std::time(nullptr), from_user, text.substr(0, length)});
}

void App::StartBridgeDashboard() {
  if (cfg_.realtime.protocol != "o2") return;
  auto authorization = ReadAuthorization();
  if (authorization.empty()) return;

  const auto& address = cfg_.bridge.listen_addr;
  in_addr ipv4{};
  if (inet_pton(AF_INET, address.c_str(), &ipv4) != 1 || ipv4.s_addr == INADDR_ANY) {
    kLog->warn("dashboard requires a concrete bridge IPv4 listen address");
    return;
  }

  auto dashboard = std::make_unique<ix::HttpServer>(kDashboardPort, address, 8, 4, AF_INET, 5, 5);
  dashboard->setOnConnectionCallback([this, auth = std::move(authorization)](
      ix::HttpRequestPtr request, std::shared_ptr<ix::ConnectionState>) {
    auto response = std::make_shared<ix::HttpResponse>();
    response->headers["Cache-Control"] = "no-store";
    response->headers["X-Content-Type-Options"] = "nosniff";
    const auto header = request->headers.find("Authorization");
    if (header == request->headers.end() || header->second.size() != auth.size() ||
        CRYPTO_memcmp(header->second.data(), auth.data(), auth.size()) != 0) {
      response->statusCode = 401;
      response->description = "Unauthorized";
      response->headers["WWW-Authenticate"] = "Basic realm=\"LX06\"";
      return response;
    }
    if (request->uri == "/remote-mic.js" && request->method == "GET") {
      response->statusCode = 200;
      response->description = "OK";
      response->headers["Content-Type"] = "text/javascript; charset=utf-8";
      response->body = kBridgeRemoteMicScript;
      return response;
    }
    if (request->uri == "/api/remote-voice" ||
        request->uri == "/api/remote-voice/stop") {
      response->headers["Content-Type"] = "application/json; charset=utf-8";
      if (request->method == "GET" && request->uri == "/api/remote-voice") {
        response->statusCode = 200;
        response->description = "OK";
        const bool available = bridge_server_->ClientConnected() && !NativeBlocked() &&
            gate_->step() == wakeup::Step::kIdle && !remote_voice_owns_input_.load() &&
            !cfg_.memory.enabled;
        response->body = nlohmann::json{{"state", RemoteVoiceStatus()}, {"available", available}}.dump();
        return response;
      }
      if (request->method == "POST") {
        const auto action = request->headers.find("X-LX06-Settings");
        if (action == request->headers.end() || action->second != "remote-voice") {
          response->statusCode = 403;
          response->description = "Forbidden";
          return response;
        }
        if (request->uri == "/api/remote-voice/stop") {
          const auto revision = remote_voice_revision_.load();
          if (revision) FinishRemoteVoice("remote_voice_stopped", revision);
          response->statusCode = 200;
          response->description = "OK";
          response->body = nlohmann::json{{"state", RemoteVoiceStatus()}}.dump();
          return response;
        }
        const auto content_type = request->headers.find("Content-Type");
        if (content_type == request->headers.end() || content_type->second != "application/octet-stream" ||
            request->body.size() < 6400 || request->body.size() > 480000 || request->body.size() % 2) {
          response->statusCode = 400;
          response->description = "Bad Request";
          response->body = R"({"error":"录音须为 0.2 至 15 秒的 16 kHz 单声道 PCM。"})";
          return response;
        }
        std::vector<uint8_t> pcm(request->body.begin(), request->body.end());
        if (!QueueRemoteVoice(std::move(pcm))) {
          response->statusCode = 409;
          response->description = "Conflict";
          response->body = R"({"error":"音箱正在使用或暂不可用，请稍后再发。"})";
          return response;
        }
        response->statusCode = 202;
        response->description = "Accepted";
        response->body = R"({"state":"queued"})";
        return response;
      }
    }
    if (request->uri == "/api/history") {
      response->headers["Content-Type"] = "application/json; charset=utf-8";
      if (request->method == "GET") {
        nlohmann::json messages = nlohmann::json::array();
        {
          std::lock_guard<std::mutex> lock(dashboard_history_mu_);
          for (const auto& entry : dashboard_history_) {
            messages.push_back({{"time", entry.time}, {"role", entry.from_user ? "user" : "assistant"},
                                {"text", entry.text}});
          }
        }
        response->statusCode = 200;
        response->description = "OK";
        response->body = messages.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
        return response;
      }
      if (request->method == "POST") {
        const auto action = request->headers.find("X-LX06-Settings");
        if (action == request->headers.end() || action->second != "clear-history") {
          response->statusCode = 403;
          response->description = "Forbidden";
          return response;
        }
        std::lock_guard<std::mutex> lock(dashboard_history_mu_);
        dashboard_history_.clear();
        response->statusCode = 200;
        response->description = "OK";
        response->body = R"({"cleared":true})";
        return response;
      }
    }
    if (request->uri == "/api/settings") {
      response->headers["Content-Type"] = "application/json; charset=utf-8";
      if (request->method == "GET") {
        auto saved = cfg_;
        bool readable = true;
        try {
          config::LoadDashboardSettings(saved);
        } catch (...) {
          readable = false;
        }
        response->statusCode = 200;
        response->description = "OK";
        response->body = nlohmann::json{
            {"active", config::DashboardSettings(cfg_)},
            {"saved", config::DashboardSettings(saved)},
            {"saved_readable", readable}}.dump();
        return response;
      }
      if (request->method == "POST") {
        // Browsers cannot send this header from another origin without CORS.
        const auto edit = request->headers.find("X-LX06-Settings");
        if (edit == request->headers.end() || edit->second != "save") {
          response->statusCode = 403;
          response->description = "Forbidden";
          return response;
        }
        if (request->body.size() > 8192) {
          response->statusCode = 400;
          response->description = "Bad Request";
          return response;
        }
        try {
          config::SaveDashboardSettings(cfg_, nlohmann::json::parse(request->body));
          response->statusCode = 200;
          response->description = "OK";
          response->body = R"({"saved":true})";
        } catch (const std::runtime_error&) {
          response->statusCode = 500;
          response->description = "Internal Server Error";
          response->body = R"({"error":"无法写入设置文件"})";
        } catch (...) {
          response->statusCode = 400;
          response->description = "Bad Request";
          response->body = R"({"error":"请检查参数范围或人设长度"})";
        }
        return response;
      }
    }
    if (request->method == "GET" && request->uri == "/api/status") {
      nlohmann::json usage = nullptr;
      try {
        usage = realtime::DailyUsage(cfg_.conversation.usage_dir).ReadToday();
      } catch (...) {
        // Usage errors don't prevent viewing the bridge status.
      }
      const auto last_latency = last_wake_to_audio_ms_.load();
      const auto score = last_wake_score_.load();
      response->statusCode = 200;
      response->description = "OK";
      response->headers["Content-Type"] = "application/json; charset=utf-8";
      response->body = nlohmann::json{
          {"connected", bridge_server_->ClientConnected()}, {"active", session_ready_.load()},
          {"usage", usage}, {"wake", last_local_wake_.load()},
          {"score", score > 0 ? nlohmann::json(score) : nlohmann::json(nullptr)},
          {"latency", last_latency >= 0 ? nlohmann::json(last_latency) : nlohmann::json(nullptr)},
          {"uplink", bridge_server_->DroppedUplinkFrames()}, {"disconnects", bridge_server_->Disconnects()},
          {"dropped", bridge_server_->DroppedPlaybackBlocks()}}.dump();
      return response;
    }
    if (request->method != "GET" || request->uri != "/") {
      response->statusCode = 404;
      response->description = "Not Found";
      return response;
    }
    response->statusCode = 200;
    response->description = "OK";
    response->headers["Content-Type"] = "text/html; charset=utf-8";
    response->headers["Referrer-Policy"] = "no-referrer";
    response->headers["Content-Security-Policy"] =
        "default-src 'none'; style-src 'unsafe-inline'; script-src 'self' 'unsafe-inline'; "
        "connect-src 'self'; frame-ancestors 'none'; form-action 'self'; base-uri 'none'";
    response->headers["Permissions-Policy"] = "microphone=(self), camera=()";
    response->body = kBridgeDashboardPage;
    return response;
  });
  const auto result = dashboard->listen();
  if (!result.first) {
    kLog->warn("dashboard could not bind {}:{}", address, kDashboardPort);
    return;
  }
  dashboard->start();
  dashboard_ = std::move(dashboard);
  dashboard_history_enabled_.store(true);
  kLog->info("dashboard listening on {}:{}", address, kDashboardPort);
}
}  // namespace xiaoai_plus::app
