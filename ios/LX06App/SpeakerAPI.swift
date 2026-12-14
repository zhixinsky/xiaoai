import Foundation
import Security

struct Connection: Codable {
    var url: URL
    var user: String
    var password: String
}

enum ConnectionStore {
    private static let identifier = [
        kSecClass as String: kSecClassGenericPassword,
        kSecAttrService as String: "cn.dokor.lx06.connection",
        kSecAttrAccount as String: "server"
    ] as [String: Any]

    static func load() -> Connection? {
        var query = identifier
        query[kSecReturnData as String] = true
        query[kSecMatchLimit as String] = kSecMatchLimitOne
        var result: CFTypeRef?
        guard SecItemCopyMatching(query as CFDictionary, &result) == errSecSuccess,
              let data = result as? Data else { return nil }
        return try? JSONDecoder().decode(Connection.self, from: data)
    }

    static func save(_ connection: Connection) throws {
        let data = try JSONEncoder().encode(connection)
        let value = [kSecValueData as String: data]
        let status = SecItemUpdate(identifier as CFDictionary, value as CFDictionary)
        if status == errSecItemNotFound {
            var item = identifier
            item[kSecValueData as String] = data
            item[kSecAttrAccessible as String] = kSecAttrAccessibleWhenUnlockedThisDeviceOnly
            guard SecItemAdd(item as CFDictionary, nil) == errSecSuccess else { throw ClientError.storage }
        } else if status != errSecSuccess {
            throw ClientError.storage
        }
    }

    static func clear() {
        SecItemDelete(identifier as CFDictionary)
    }
}

enum ClientError: LocalizedError {
    case invalidURL, storage, auth, unsupported, service(String), invalidResponse
    var errorDescription: String? {
        switch self {
        case .invalidURL: return "请输入完整的 HTTPS 控制台地址。"
        case .storage: return "无法将登录资料保存到钥匙串。"
        case .auth: return "登录失败，请检查控制台用户名和密码。"
        case .unsupported: return "这个服务器没有提供所需的接口，请确认已升级群晖镜像。"
        case let .service(message): return message
        case .invalidResponse: return "服务器返回了无法读取的内容。"
        }
    }
}

final class DirectConnection: NSObject, URLSessionTaskDelegate {
    func urlSession(_ session: URLSession, task: URLSessionTask,
                    willPerformHTTPRedirection response: HTTPURLResponse,
                    newRequest request: URLRequest,
                    completionHandler: @escaping (URLRequest?) -> Void) {
        completionHandler(nil)
    }
}

struct SpeakerStatus: Decodable {
    let connected, active: Bool
    let usage, wake, latency, uplink, disconnects, dropped: Int?
    let score: Double?
}

struct Message: Decodable, Equatable {
    let time: Int
    let role, text: String
    var fromUser: Bool { role == "user" }
}

enum VoiceMode: String, CaseIterable {
    case ask, relay
    var title: String { self == .ask ? "直接提问" : "请助手转述" }
}

enum SenderRole: String, CaseIterable {
    case father, mother, grandfather, grandmother, family
    case maternalGrandfather = "maternal-grandfather"
    case maternalGrandmother = "maternal-grandmother"

    var title: String {
        switch self {
        case .father: return "爸爸"
        case .mother: return "妈妈"
        case .grandfather: return "爷爷"
        case .grandmother: return "奶奶"
        case .maternalGrandfather: return "外公"
        case .maternalGrandmother: return "外婆"
        case .family: return "家人"
        }
    }
}

struct VoiceStatus: Decodable {
    let state: String
    let available: Bool?
    var relay: Bool? = nil
    var textInput: Bool? = nil

    enum CodingKeys: String, CodingKey {
        case state, available, relay
        case textInput = "text_input"
    }
    var busy: Bool { ["queued", "connecting", "waiting", "speaking"].contains(state) }
    var label: String {
        switch state {
        case "queued": return "录音已发送"
        case "connecting": return "正在连接助手"
        case "waiting": return "助手正在处理"
        case "speaking": return "正在音箱播报"
        case "done": return "播报完成"
        case "stopped": return "已停止回复"
        case "failed": return "这次未能完成，请重试"
        default: return available == true ? "可以开始说话" : "音箱忙或暂不可用"
        }
    }
}

struct WakePolicy: Codable, Equatable {
    enum Mode: String, Codable {
        case always, disabled, scheduled
    }

    var mode: Mode
    var startMinute: Int
    var endMinute: Int

    enum CodingKeys: String, CodingKey {
        case mode
        case startMinute = "start_minute"
        case endMinute = "end_minute"
    }

    var isValid: Bool { mode != .scheduled || startMinute != endMinute }
}

struct VoiceSettings: Codable, Equatable {
    var shift: Int
    var gain: Double
    var idle: Int
    var role: String

    enum CodingKeys: String, CodingKey {
        case shift = "s32_shift", gain = "playback_gain", idle = "idle_seconds", role = "system_role"
    }
}

struct SettingsSnapshot: Decodable {
    let active, saved: VoiceSettings
}

struct Acknowledgement: Decodable {
    let saved, cleared: Bool?
}

struct SpeakerAPI {
    let connection: Connection
    private static let session = URLSession(configuration: .ephemeral,
                                             delegate: DirectConnection(), delegateQueue: nil)

    func request<Value: Decodable>(_ endpoint: String, method: String = "GET",
                                   action: String? = nil, body: Data? = nil,
                                   type: String = "application/json", mode: VoiceMode? = nil,
                                   sender: SenderRole? = nil) async throws -> Value {
        var request = URLRequest(url: connection.url.appendingPathComponent("api").appendingPathComponent(endpoint))
        request.httpMethod = method
        request.timeoutInterval = 15
        let credentials = Data("\(connection.user):\(connection.password)".utf8).base64EncodedString()
        request.setValue("Basic \(credentials)", forHTTPHeaderField: "Authorization")
        if let action { request.setValue(action, forHTTPHeaderField: "X-LX06-Settings") }
        if let mode { request.setValue(mode.rawValue, forHTTPHeaderField: "X-LX06-Voice-Mode") }
        if let sender { request.setValue(sender.rawValue, forHTTPHeaderField: "X-LX06-Sender") }
        if let body {
            request.setValue(type, forHTTPHeaderField: "Content-Type")
            request.httpBody = body
        }
        let (data, response) = try await Self.session.data(for: request)
        guard let http = response as? HTTPURLResponse else { throw ClientError.invalidResponse }
        switch http.statusCode {
        case 200..<300: break
        case 401: throw ClientError.auth
        case 404: throw ClientError.unsupported
        default:
            let serverMessage = (try? JSONDecoder().decode([String: String].self, from: data))?["error"]
            throw ClientError.service(serverMessage ?? "服务器请求失败（\(http.statusCode)）。")
        }
        return try JSONDecoder().decode(Value.self, from: data)
    }
}
