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
#include "config/dashboard_settings.hpp"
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
<title>LX06 豆包</title>
<style>
body{{font:17px system-ui,sans-serif;max-width:36rem;margin:3rem auto;padding:0 1.25rem;color:#17211c;background:#f1f5f2}}
h1{{font-size:2rem}}dl,form{{background:#fff;border:1px solid #cdd8cf;border-radius:1rem;padding:1rem 1.25rem}}
div{{display:flex;justify-content:space-between;gap:1rem;padding:.8rem 0;border-bottom:1px solid #e4eae5}}
div:last-child{{border:0}}dd{{margin:0;font-weight:600;text-align:right}}p{{color:#43534a;font-size:.9rem}}
label{{display:block;margin:.8rem 0}}input,textarea,button{{font:inherit;box-sizing:border-box}}
input,textarea{{display:block;width:100%;padding:.4rem;border:1px solid #9aa99e;border-radius:.35rem}}
textarea{{min-height:6rem}}button{{padding:.45rem .8rem;cursor:pointer}}
</style>
<h1>LX06 豆包</h1><h2>运行诊断</h2><dl>
<div><dt>音箱</dt><dd>{}</dd></div><div><dt>O2 会话</dt><dd>{}</dd></div>
<div><dt>最近唤醒</dt><dd>{}</dd></div><div><dt>今日用量（Token）</dt><dd>{}</dd></div>
<div><dt>最近识别分数</dt><dd>{}</dd></div>
<div><dt>唤醒到首个云端音频</dt><dd>{}</dd></div>
<div><dt>上行缺帧 / 断线</dt><dd>{} / {}</dd></div>
<div><dt>播放队列丢块</dt><dd>{}</dd></div>
</dl>
<button type="button" id="refresh">刷新状态</button>
<h2>设置</h2>
<form id="settings">
<label>拾音位移（越低越灵敏）<input name="s32_shift" type="number" min="8" max="16" required></label>
<label>播放增益<input name="playback_gain" type="number" min=".1" max="3" step=".01" required></label>
<label>空闲退出（秒）<input name="idle_seconds" type="number" min="1" max="900" required></label>
<label>人设<textarea name="system_role" maxlength="1500" required></textarea></label>
<p>保存后在下次重启容器时生效。</p>
<button id="save" disabled>保存设置</button><p id="message" role="status"></p>
</form>)HTML",
        bridge_server_->ClientConnected() ? "已连接" : "未连接",
        session_ready_.load() ? "进行中" : "空闲", last_wake, usage,
        last_wake_score_.load() > 0 ? fmt::format("{:.3f}", last_wake_score_.load()) : "—",
        last_wake_to_audio_ms_.load() >= 0 ? fmt::format("{} ms", last_wake_to_audio_ms_.load()) : "—",
        bridge_server_->DroppedUplinkFrames(), bridge_server_->Disconnects(),
        bridge_server_->DroppedPlaybackBlocks());
    response->body += R"HTML(
<script>
const form = document.querySelector('#settings');
const message = document.querySelector('#message');
const save = document.querySelector('#save');
let dirty = false;
form.addEventListener('input', () => { dirty = true; });
document.querySelector('#refresh').onclick = () => {
  if (!dirty || confirm('放弃未保存的修改并刷新？')) location.reload();
};
async function load() {
  const response = await fetch('/api/settings');
  if (!response.ok) throw new Error();
  const data = await response.json();
  for (const [key, value] of Object.entries(data.saved)) {
    form.elements[key].value = key === 'playback_gain' ? Number(value).toFixed(2) : value;
  }
  message.textContent = !data.saved_readable ? '设置文件无效，页面显示当前生效值。' :
    JSON.stringify(data.active) !== JSON.stringify(data.saved) ? '有已保存的设置，等待重启。' : '';
  save.disabled = false;
}
load().catch(() => { message.textContent = '读取设置失败。'; });
form.onsubmit = async event => {
  event.preventDefault();
  save.disabled = true;
  const data = Object.fromEntries(new FormData(form));
  for (const key of ['s32_shift', 'playback_gain', 'idle_seconds']) data[key] = Number(data[key]);
  try {
    const response = await fetch('/api/settings', {
      method: 'POST', headers: {'Content-Type': 'application/json', 'X-LX06-Settings': 'save'},
      body: JSON.stringify(data)
    });
    const result = await response.json();
    if (!response.ok) throw new Error(result.error || '保存失败。');
    dirty = false;
    message.textContent = '已保存。重启容器后生效。';
  } catch (error) {
    message.textContent = error.message || '保存失败。';
  } finally {
    save.disabled = false;
  }
};
</script></html>)HTML";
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
