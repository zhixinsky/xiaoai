#include "app/app.hpp"

#include <arpa/inet.h>
#include <ctime>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <ixwebsocket/IXHttpServer.h>
#include <openssl/crypto.h>
#include <openssl/evp.h>

#include "common/log.hpp"
#include "realtime/daily_usage.hpp"

namespace xiaoai_plus::app {
namespace {
auto kLog = GetLogger("dashboard");
constexpr int kDashboardPort = 8088;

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
    if (request->method != "GET" || request->uri != "/") {
      response->statusCode = 404;
      response->description = "Not Found";
      return response;
    }

    std::string usage = "暂不可用";
    try {
      usage = std::to_string(realtime::DailyUsage(cfg_.conversation.usage_dir).ReadToday());
    } catch (...) {
      // A usage-file error does not prevent viewing connection status.
    }
    const auto wake = last_local_wake_.load();
    const auto now = std::time(nullptr);
    const std::string last_wake = wake > 0 && now >= wake
        ? std::to_string(now - wake) + " 秒前" : "本次运行尚无记录";

    response->statusCode = 200;
    response->description = "OK";
    response->headers["Content-Type"] = "text/html; charset=utf-8";
    response->body = fmt::format(R"HTML(<!doctype html>
<html lang="zh-CN"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta http-equiv="refresh" content="5"><title>LX06 豆包</title>
<style>
body{{font:17px system-ui,sans-serif;max-width:36rem;margin:3rem auto;padding:0 1.25rem;color:#17211c;background:#f1f5f2}}
h1{{font-size:2rem}}dl{{background:#fff;border:1px solid #cdd8cf;border-radius:1rem;padding:1rem 1.25rem}}
div{{display:flex;justify-content:space-between;gap:1rem;padding:.8rem 0;border-bottom:1px solid #e4eae5}}
div:last-child{{border:0}}dd{{margin:0;font-weight:600;text-align:right}}p{{color:#43534a;font-size:.9rem}}
</style>
<h1>LX06 豆包</h1><dl>
<div><dt>音箱</dt><dd>{}</dd></div><div><dt>O2 会话</dt><dd>{}</dd></div>
<div><dt>最近唤醒</dt><dd>{}</dd></div><div><dt>今日用量（Token）</dt><dd>{}</dd></div>
</dl><p>每 5 秒刷新</p></html>)HTML",
        bridge_server_->ClientConnected() ? "已连接" : "未连接",
        session_ready_.load() ? "进行中" : "空闲", last_wake, usage);
    return response;
  });
  const auto result = dashboard->listen();
  if (!result.first) {
    kLog->warn("dashboard could not bind {}:{}", address, kDashboardPort);
    return;
  }
  dashboard->start();
  dashboard_ = std::move(dashboard);
  kLog->info("dashboard listening on {}:{}", address, kDashboardPort);
}
}  // namespace xiaoai_plus::app
