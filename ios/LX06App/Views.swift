import SwiftUI

extension Color {
    static let bridgeAccent = Color(red: 0.78, green: 0.31, blue: 0.10)
}

private extension View {
    @ViewBuilder
    func speakerActionStyle(prominent: Bool = false) -> some View {
        if #available(iOS 26.0, *) {
            if prominent {
                self.buttonStyle(.glassProminent)
            } else {
                self.buttonStyle(.glass)
            }
        } else if prominent {
            self.buttonStyle(.borderedProminent)
        } else {
            self.buttonStyle(.bordered)
        }
    }

    @ViewBuilder
    func microphoneSurface(recording: Bool) -> some View {
        let color = recording ? Color.red : .bridgeAccent
        if #available(iOS 26.0, *) {
            self.glassEffect(.regular.tint(color).interactive(), in: Circle())
        } else {
            self.foregroundStyle(.white).background(color, in: Circle())
        }
    }
}

struct ConnectView: View {
    @ObservedObject var model: SpeakerModel
    @State private var address = "https://mi.dokor.cn"
    @State private var username = "admin"
    @State private var password = ""

    var body: some View {
        ScrollView {
            VStack(alignment: .leading, spacing: 24) {
                Image("SpeakerArtwork")
                    .resizable()
                    .scaledToFill()
                    .frame(width: 82, height: 82)
                    .clipShape(RoundedRectangle(cornerRadius: 23))
                    .accessibilityHidden(true)
                VStack(alignment: .leading, spacing: 6) {
                    Text("连接家中音箱").font(.largeTitle.bold())
                    Text("输入 LX06 控制台的地址和登录信息。").foregroundStyle(.secondary)
                }
                VStack(spacing: 0) {
                    TextField("HTTPS 地址", text: $address)
                        .textContentType(.URL).keyboardType(.URL)
                    Divider().padding(.vertical, 12)
                    TextField("用户名", text: $username).textContentType(.username)
                    Divider().padding(.vertical, 12)
                    SecureField("控制台密码", text: $password).textContentType(.password)
                }
                .textInputAutocapitalization(.never)
                .autocorrectionDisabled()
                .padding(16)
                .background(.background, in: RoundedRectangle(cornerRadius: 20))
                Button {
                    Task {
                        await model.connect(address: address, username: username, password: password)
                        if model.connection != nil { password = "" }
                    }
                } label: {
                    Group {
                        if model.connecting { ProgressView().tint(.white) }
                        else { Text("连接音箱").fontWeight(.semibold) }
                    }
                    .frame(maxWidth: .infinity).padding(.vertical, 7)
                }
                .speakerActionStyle(prominent: true)
                .controlSize(.large)
                .disabled(password.isEmpty || model.connecting)
            }
            .frame(maxWidth: 460)
            .padding(24)
            .padding(.top, 54)
            .frame(maxWidth: .infinity)
        }
        .background(Color(uiColor: .systemGroupedBackground))
        .scrollDismissesKeyboard(.interactively)
    }
}

struct TalkView: View {
    private enum InputMode: String {
        case voice, text
    }

    @ObservedObject var model: SpeakerModel
    @AppStorage("lx06TalkInputMode") private var inputMode: InputMode = .voice
    @State private var held = false
    @State private var typedMessage = ""
    @FocusState private var typing: Bool
    @AppStorage("lx06VoiceMode") private var mode: VoiceMode = .ask
    @AppStorage("lx06SenderRole") private var sender: SenderRole = .father

    var body: some View {
        ScrollView {
            VStack(spacing: 18) {
                HStack(spacing: 14) {
                    Image("SpeakerArtwork")
                        .resizable()
                        .scaledToFill()
                        .frame(width: 48, height: 48)
                        .clipShape(RoundedRectangle(cornerRadius: 14))
                        .accessibilityHidden(true)
                    VStack(alignment: .leading, spacing: 3) {
                        Text("家中音箱").font(.headline)
                        Text("小爱音箱 · LX06").font(.subheadline).foregroundStyle(.secondary)
                    }
                    Spacer()
                    Label(model.status?.connected == true ? "在线" : "未连接",
                          systemImage: "circle.fill")
                        .font(.footnote.weight(.semibold))
                        .foregroundStyle(model.status?.connected == true ? Color.bridgeAccent : .secondary)
                        .labelStyle(.titleOnly)
                }
                .padding(16)
                .background(.background, in: RoundedRectangle(cornerRadius: 22))
                VStack(alignment: .leading, spacing: 12) {
                    Picker("喊话模式", selection: $mode) {
                        ForEach(VoiceMode.allCases, id: \.self) { Text($0.title).tag($0) }
                    }
                    .pickerStyle(.segmented)
                    if mode == .relay {
                        Picker("我的身份", selection: $sender) {
                            ForEach(SenderRole.allCases, id: \.self) { Text($0.title).tag($0) }
                        }
                        .pickerStyle(.menu)
                        Text("助手会以你的身份转达语音或文字。")
                            .font(.footnote).foregroundStyle(.secondary)
                    } else {
                        Text("在这里提问，家里的音箱会播报回复。")
                            .font(.footnote).foregroundStyle(.secondary)
                    }
                }
                .padding(16)
                .background(.background, in: RoundedRectangle(cornerRadius: 22))
                .disabled(model.preparing || model.recording || model.sending || model.voice.busy)
                Picker("输入方式", selection: $inputMode) {
                    Label("语音", systemImage: "mic").tag(InputMode.voice)
                    Label("文字", systemImage: "keyboard").tag(InputMode.text)
                }
                .pickerStyle(.segmented)
                .disabled(model.preparing || model.recording || model.sending)
                if inputMode == .voice {
                    VStack(spacing: 17) {
                        Text(model.recording ? "松开发送" : "按住说话")
                            .font(.title2.weight(.semibold))
                        Image(systemName: model.recording ? "waveform" : "mic.fill")
                            .font(.system(size: 37, weight: .medium))
                            .frame(width: 108, height: 108)
                            .microphoneSurface(recording: model.recording)
                            .opacity(model.voice.available == true || model.recording ? 1 : 0.5)
                            .contentShape(Circle())
                            .gesture(DragGesture(minimumDistance: 0)
                                .onChanged { _ in
                                    guard !held else { return }
                                    held = true
                                    model.beginPress(mode: mode, sender: sender)
                                }
                                .onEnded { _ in
                                    held = false
                                    model.release(send: true)
                                })
                            .accessibilityLabel(model.recording ? "发送录音" : "开始录音")
                            .accessibilityAddTraits(.isButton)
                            .accessibilityAction {
                                if model.recording { model.release(send: true) }
                                else { model.beginPress(mode: mode, sender: sender) }
                            }
                        Text(model.recording ? "正在录音 · 最长 15 秒" :
                             model.preparing ? "正在准备麦克风" :
                             model.sending ? "正在发送录音" : model.voice.label)
                        .font(.subheadline)
                        .foregroundStyle(.secondary)
                        .accessibilityAddTraits(.updatesFrequently)
                        if model.recording || model.preparing {
                            Button("取消录音") { held = false; model.release(send: false) }
                                .speakerActionStyle()
                        } else if model.voice.busy {
                            Button("停止回复", role: .destructive) { Task { await model.stopReply() } }
                                .speakerActionStyle()
                        }
                    }
                    .frame(maxWidth: .infinity).padding(.vertical, 36)
                    .background(.background, in: RoundedRectangle(cornerRadius: 24))
                } else {
                    VStack(alignment: .leading, spacing: 12) {
                        Label("打字发送", systemImage: "keyboard")
                            .font(.headline)
                        TextField(mode == .ask ? "输入你的问题" : "输入想转述的话",
                                  text: $typedMessage, axis: .vertical)
                            .lineLimit(2...6)
                            .focused($typing)
                            .padding(12)
                            .background(Color(uiColor: .secondarySystemGroupedBackground),
                                        in: RoundedRectangle(cornerRadius: 12))
                        HStack {
                            if model.voice.textInput != true {
                                Text("文字发送需要支持文字输入的群晖版本").font(.caption).foregroundStyle(.secondary)
                            }
                            Spacer()
                            Button {
                                let draft = typedMessage
                                Task {
                                    if await model.sendText(draft, mode: mode, sender: sender) {
                                        if typedMessage == draft { typedMessage = "" }
                                        typing = false
                                    }
                                }
                            } label: {
                                Label("发送", systemImage: "arrow.up.circle.fill").fontWeight(.semibold)
                            }
                            .speakerActionStyle(prominent: true)
                            .disabled(model.voice.textInput != true || model.voice.available != true ||
                                      model.recording || model.preparing || model.sending ||
                                      typedMessage.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty)
                        }
                    }
                    .padding(16)
                    .background(.background, in: RoundedRectangle(cornerRadius: 20))
                }
                if let status = model.status {
                    HStack {
                        metric("今日用量", status.usage.map { $0.formatted() + " Token" } ?? "—")
                        Divider()
                        metric("唤醒到首音", status.latency.map { "\($0) ms" } ?? "—")
                    }
                    .padding(16)
                    .background(.background, in: RoundedRectangle(cornerRadius: 20))
                }
            }
            .frame(maxWidth: 600).padding(20).frame(maxWidth: .infinity)
        }
        .background(Color(uiColor: .systemGroupedBackground))
        .navigationTitle("喊话")
        .onChange(of: inputMode) { _, mode in
            if mode == .voice { typing = false }
        }
        .refreshable { await model.refreshVoice() }
        .task {
            while !Task.isCancelled {
                await model.refreshVoice()
                try? await Task.sleep(for: .seconds(2))
            }
        }
        .onDisappear { held = false; model.release(send: false) }
    }

    private func metric(_ title: String, _ value: String) -> some View {
        VStack(alignment: .leading, spacing: 4) {
            Text(title).font(.footnote).foregroundStyle(.secondary)
            Text(value).font(.subheadline.weight(.semibold)).monospacedDigit()
        }
        .frame(maxWidth: .infinity, alignment: .leading)
    }
}

struct HistoryView: View {
    @Environment(\.scenePhase) private var scenePhase
    @ObservedObject var model: SpeakerModel
    @State private var confirm = false
    @State private var visible = false

    private var autoRefresh: Bool { visible && scenePhase == .active }

    var body: some View {
        Group {
            if model.messages.isEmpty {
                ContentUnavailableView("暂无对话", systemImage: "bubble.left.and.bubble.right",
                                       description: Text("这里显示群晖本次运行中的最近对话。"))
            } else {
                List {
                    ForEach(Array(model.messages.enumerated()), id: \.offset) { _, entry in
                        VStack(alignment: entry.fromUser ? .trailing : .leading, spacing: 5) {
                            HStack(spacing: 5) {
                                Text(entry.fromUser ? "你" : "助手").fontWeight(.semibold)
                                Text(Date(timeIntervalSince1970: TimeInterval(entry.time)), style: .time)
                            }
                            .font(.caption).foregroundStyle(.secondary)
                            Text(entry.text).textSelection(.enabled).padding(12)
                                .background(entry.fromUser ? Color.bridgeAccent.opacity(0.12) :
                                                Color(uiColor: .secondarySystemGroupedBackground),
                                            in: RoundedRectangle(cornerRadius: 15))
                        }
                        .frame(maxWidth: .infinity, alignment: entry.fromUser ? .trailing : .leading)
                        .listRowSeparator(.hidden).listRowBackground(Color.clear)
                    }
                }
                .listStyle(.plain)
            }
        }
        .navigationTitle("对话")
        .toolbar {
            Button("清空", systemImage: "trash") { confirm = true }
                .labelStyle(.iconOnly).disabled(model.messages.isEmpty)
        }
        .confirmationDialog("清空群晖本次运行的对话？", isPresented: $confirm, titleVisibility: .visible) {
            Button("清空对话", role: .destructive) { Task { await model.clearMessages() } }
        }
        .refreshable { await model.refreshMessages() }
        .onAppear { visible = true }
        .onDisappear { visible = false }
        .task(id: autoRefresh) {
            guard autoRefresh else { return }
            await model.refreshMessages()
            while !Task.isCancelled {
                do {
                    try await Task.sleep(for: .seconds(2))
                } catch {
                    return
                }
                await model.refreshMessages(reportErrors: false)
            }
        }
    }
}

struct SettingsView: View {
    @ObservedObject var model: SpeakerModel
    @State private var draft: VoiceSettings?
    @State private var confirmSignOut = false
    @State private var roleEditorFrame = CGRect.null
    @FocusState private var editingRole: Bool

    var body: some View {
        Form {
            WakePolicySection(model: model)
            if let binding = Binding($draft) {
                Section("音箱") {
                    Stepper("拾音位移 \(binding.shift.wrappedValue)", value: binding.shift, in: 8...16)
                    VStack(alignment: .leading, spacing: 5) {
                        Text("播放增益 \(binding.gain.wrappedValue, specifier: "%.2f")")
                        Slider(value: binding.gain, in: 0.1...3, step: 0.05)
                            .accessibilityLabel("播放增益")
                    }
                    Stepper("空闲退出 \(binding.idle.wrappedValue) 秒", value: binding.idle, in: 1...900)
                }
                Section("助手人设") {
                    TextEditor(text: binding.role)
                        .frame(minHeight: 110)
                        .focused($editingRole)
                        .accessibilityLabel("助手人设")
                        .onGeometryChange(for: CGRect.self) { proxy in
                            proxy.frame(in: .global)
                        } action: { frame in
                            roleEditorFrame = frame
                        }
                }
                if model.pendingSettings {
                    Section {
                        Text("有已保存的设置，重启群晖容器后生效。")
                            .foregroundStyle(.secondary)
                    }
                }
            } else {
                Button("加载设置") { Task { await model.loadSettings(); draft = model.settings } }
            }
            Section("连接") {
                if let host = model.connection?.url.host { LabeledContent("服务器", value: host) }
                Button("退出登录", role: .destructive) { confirmSignOut = true }
            }
        }
        .scrollDismissesKeyboard(.interactively)
        .simultaneousGesture(
            SpatialTapGesture(coordinateSpace: .global).onEnded { tap in
                if !roleEditorFrame.contains(tap.location) { editingRole = false }
            },
            including: editingRole ? .all : .subviews
        )
        .navigationTitle("设置")
        .onDisappear { editingRole = false }
        .toolbar {
            ToolbarItem(placement: .confirmationAction) {
                Button("保存") {
                    if let draft { Task { await model.saveSettings(draft) } }
                }
                .disabled(draft == nil)
            }
        }
        .confirmationDialog("退出登录？", isPresented: $confirmSignOut, titleVisibility: .visible) {
            Button("退出登录", role: .destructive) { model.signOut() }
        }
        .task {
            await model.loadSettings()
            if !Task.isCancelled { draft = model.settings }
        }
    }
}


private struct WakePolicySection: View {
    let model: SpeakerModel
    @State private var policy: WakePolicy?
    @State private var saved: WakePolicy?
    @State private var saving = false
    @State private var unsupported = false
    @State private var loadFailed = false
    private let clock = TimeZone(secondsFromGMT: 0)!

    var body: some View {
        Section {
            if let draft = Binding($policy) {
                Picker("语音唤醒", selection: draft.mode) {
                    Text("全天允许").tag(WakePolicy.Mode.always)
                    Text("手动禁用").tag(WakePolicy.Mode.disabled)
                    Text("指定时段").tag(WakePolicy.Mode.scheduled)
                }
                .pickerStyle(.segmented)
                .disabled(saving)
                if draft.mode.wrappedValue == .scheduled {
                    DatePicker("每天开始", selection: timeBinding(draft.startMinute), displayedComponents: .hourAndMinute)
                        .environment(\.timeZone, clock)
                        .disabled(saving)
                    DatePicker("每天结束", selection: timeBinding(draft.endMinute), displayedComponents: .hourAndMinute)
                        .environment(\.timeZone, clock)
                        .disabled(saving)
                    if !draft.wrappedValue.isValid {
                        Text("开始和结束时间不能相同。").font(.footnote).foregroundStyle(.secondary)
                    }
                }
                Button(saving ? "正在应用…" : "应用唤醒设置") {
                    let selection = draft.wrappedValue
                    saving = true
                    Task {
                        defer { saving = false }
                        do {
                            let updated = try await model.saveWakePolicy(selection)
                            policy = updated
                            saved = updated
                        } catch is CancellationError {
                            return
                        } catch {
                            model.error = error.localizedDescription
                        }
                    }
                }
                .disabled(saving || !draft.wrappedValue.isValid || draft.wrappedValue == saved)
            } else if unsupported {
                Text("请升级群晖容器以使用唤醒管理。").foregroundStyle(.secondary)
            } else if loadFailed {
                Button("重新加载唤醒设置") {
                    Task { await load() }
                }
            } else {
                ProgressView("正在读取唤醒设置")
            }
        } header: {
            Text("唤醒管理")
        } footer: {
            Text("每天按群晖本地时间执行。结束时间早于开始时间时跨到次日。设置应用后立即影响新的唤醒。")
        }
        .task { await load() }
    }

    private func load() async {
        loadFailed = false
        do {
            let active = try await model.loadWakePolicy()
            guard !Task.isCancelled else { return }
            policy = active
            saved = active
        } catch ClientError.unsupported {
            unsupported = true
        } catch {
            if !Task.isCancelled { loadFailed = true }
        }
    }

    private func timeBinding(_ minute: Binding<Int>) -> Binding<Date> {
        Binding {
            Date(timeIntervalSince1970: TimeInterval(minute.wrappedValue * 60))
        } set: { date in
            var calendar = Calendar(identifier: .gregorian)
            calendar.timeZone = clock
            minute.wrappedValue = calendar.component(.hour, from: date) * 60
                + calendar.component(.minute, from: date)
        }
    }
}
