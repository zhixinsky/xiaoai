import AVFoundation
import SwiftUI

@MainActor
final class SpeakerModel: ObservableObject {
    @Published private(set) var connection = ConnectionStore.load()
    @Published var status: SpeakerStatus?
    @Published var voice = VoiceStatus(state: "idle", available: false)
    @Published var messages: [Message] = []
    @Published var settings: VoiceSettings?
    @Published var pendingSettings = false
    @Published var error: String?
    @Published var notice: String?
    @Published var connecting = false
    @Published var recording = false
    @Published var preparing = false
    @Published var sending = false

    private let recorder = PhoneRecorder()
    private var historyRequest = UUID()
    private var clearingHistory = false
    private var press = UUID()
    private var recordingMode: VoiceMode = .ask
    private var recordingSender: SenderRole = .father
    private var stopTimer: Task<Void, Never>?
    private var api: SpeakerAPI? { connection.map { SpeakerAPI(connection: $0) } }

    func connect(address: String, username: String, password: String) async {
        guard let parts = URLComponents(string: address.trimmingCharacters(in: .whitespacesAndNewlines)),
              parts.scheme?.lowercased() == "https", parts.host != nil,
              parts.user == nil, parts.password == nil, parts.query == nil, parts.fragment == nil,
              let url = parts.url, !username.contains(":"), !password.isEmpty else {
            error = ClientError.invalidURL.localizedDescription
            return
        }
        connecting = true
        defer { connecting = false }
        let candidate = Connection(url: url, user: username, password: password)
        do {
            let check: SpeakerStatus = try await SpeakerAPI(connection: candidate).request("status")
            try ConnectionStore.save(candidate)
            connection = candidate
            status = check
            error = nil
            await refreshVoice()
        } catch { self.error = error.localizedDescription }
    }

    func signOut() {
        release(send: false)
        ConnectionStore.clear()
        connection = nil
        status = nil
        voice = VoiceStatus(state: "idle", available: false)
        historyRequest = UUID()
        messages = []
        settings = nil
        error = nil
        notice = nil
    }

    private func isCancelled(_ error: Error) -> Bool {
        Task.isCancelled || error is CancellationError || (error as? URLError)?.code == .cancelled
    }

    func refreshVoice() async {
        guard let api else { return }
        do {
            let next: VoiceStatus = try await api.request("remote-voice")
            let speaker: SpeakerStatus = try await api.request("status")
            guard !Task.isCancelled, connection?.url == api.connection.url else { return }
            voice = next
            status = speaker
        } catch {
            guard !isCancelled(error), connection?.url == api.connection.url else { return }
            voice = VoiceStatus(state: "idle", available: false)
            status = nil
        }
    }

    func refreshMessages(reportErrors: Bool = true) async {
        guard let api, !clearingHistory else { return }
        let request = UUID()
        historyRequest = request
        do {
            let result: [Message] = try await api.request("history")
            guard !Task.isCancelled, historyRequest == request else { return }
            if messages != result { messages = result }
        } catch {
            guard reportErrors, historyRequest == request, !isCancelled(error) else { return }
            self.error = error.localizedDescription
        }
    }

    func clearMessages() async {
        guard let api, !clearingHistory else { return }
        clearingHistory = true
        let request = UUID()
        historyRequest = request
        defer { clearingHistory = false }
        do {
            let _: Acknowledgement = try await api.request("history", method: "POST", action: "clear-history")
            if historyRequest == request { messages = [] }
        } catch {
            if historyRequest == request { self.error = error.localizedDescription }
        }
    }

    func loadWakePolicy() async throws -> WakePolicy {
        guard let api else { throw CancellationError() }
        return try await api.request("wake-policy")
    }

    func saveWakePolicy(_ policy: WakePolicy) async throws -> WakePolicy {
        guard let api else { throw CancellationError() }
        return try await api.request("wake-policy", method: "POST", action: "save-wake-policy",
                                     body: JSONEncoder().encode(policy))
    }

    func loadSettings() async {
        guard let api else { return }
        do {
            let snapshot: SettingsSnapshot = try await api.request("settings")
            guard !Task.isCancelled, connection?.url == api.connection.url else { return }
            settings = snapshot.saved
            pendingSettings = snapshot.active != snapshot.saved
        } catch {
            guard !isCancelled(error), connection?.url == api.connection.url else { return }
            self.error = error.localizedDescription
        }
    }

    func saveSettings(_ settings: VoiceSettings) async {
        guard let api else { return }
        do {
            let _: Acknowledgement = try await api.request("settings", method: "POST", action: "save",
                                                           body: JSONEncoder().encode(settings))
            self.settings = settings
            pendingSettings = true
            notice = "设置已保存，重启群晖容器后生效。"
        } catch { self.error = error.localizedDescription }
    }

    func beginPress(mode: VoiceMode, sender: SenderRole) {
        guard connection != nil, voice.available == true, !preparing, !recording, !sending else { return }
        if mode == .relay && voice.relay != true {
            error = "目前的群晖服务还不支持转述模式，请更新容器。"
            return
        }
        recordingMode = mode
        recordingSender = sender
        let current = UUID()
        press = current
        preparing = true
        notice = nil
        Task {
            let allowed = await AVAudioApplication.requestRecordPermission()
            guard press == current else { return }
            preparing = false
            guard allowed else { error = RecordingError.permission.localizedDescription; return }
            do {
                try recorder.start()
                recording = true
                stopTimer = Task {
                    try? await Task.sleep(for: .seconds(15))
                    if !Task.isCancelled, press == current { release(send: true) }
                }
            } catch { self.error = error.localizedDescription }
        }
    }

    func release(send: Bool) {
        press = UUID()
        preparing = false
        stopTimer?.cancel()
        stopTimer = nil
        guard recording else { return }
        recording = false
        guard send, let api else { recorder.discard(); return }
        do {
            let data = try recorder.stop()
            sending = true
            let mode = recordingMode, sender = recordingSender
            Task {
                defer { sending = false }
                do {
                    let reply: VoiceStatus = try await api.request("remote-voice", method: "POST",
                        action: "remote-voice", body: data, type: "application/octet-stream", mode: mode,
                        sender: mode == .relay ? sender : nil)
                    if connection?.url == api.connection.url { voice = reply }
                } catch { self.error = error.localizedDescription }
            }
        } catch { self.error = error.localizedDescription }
    }

    func sendText(_ value: String, mode: VoiceMode, sender: SenderRole) async -> Bool {
        guard let api, voice.available == true, !preparing, !recording, !sending else { return false }
        guard voice.textInput == true, mode != .relay || voice.relay == true else {
            error = "目前的群晖服务还不支持这个文字模式，请更新容器。"
            return false
        }
        let text = value.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !text.isEmpty, text.utf8.count <= 1500 else {
            error = "请输入文字，最多约 500 个汉字。"
            return false
        }
        sending = true
        defer { sending = false }
        do {
            let body = try JSONEncoder().encode(["text": text])
            voice = try await api.request("remote-voice", method: "POST", action: "remote-voice",
                                          body: body, mode: mode, sender: mode == .relay ? sender : nil)
            return true
        } catch {
            self.error = error.localizedDescription
            return false
        }
    }

    func stopReply() async {
        guard let api else { return }
        do {
            voice = try await api.request("remote-voice/stop", method: "POST", action: "remote-voice")
        } catch { self.error = error.localizedDescription }
    }
}

@main
struct LX06App: App {
    @Environment(\.scenePhase) private var scene
    @StateObject private var model = SpeakerModel()

    var body: some Scene {
        WindowGroup {
            Group {
                if model.connection == nil {
                    ConnectView(model: model)
                } else {
                    TabView {
                        NavigationStack { TalkView(model: model) }
                            .tabItem { Label("喊话", systemImage: "waveform") }
                        NavigationStack { HistoryView(model: model) }
                            .tabItem { Label("对话", systemImage: "bubble.left.and.bubble.right") }
                        NavigationStack { SettingsView(model: model) }
                            .tabItem { Label("设置", systemImage: "gearshape") }
                    }
                }
            }
            .tint(.bridgeAccent)
            .alert("提示", isPresented: Binding(get: { model.error != nil },
                                                set: { if !$0 { model.error = nil } })) {
                Button("好", role: .cancel) { model.error = nil }
            } message: { Text(model.error ?? "") }
            .onChange(of: scene) { _, phase in
                if phase != .active { model.release(send: false) }
            }
        }
    }
}
