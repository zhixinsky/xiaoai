import AVFoundation

enum RecordingError: LocalizedError {
    case permission, recording, length
    var errorDescription: String? {
        switch self {
        case .permission: return "请在 iPhone 设置中允许 LX06 使用麦克风。"
        case .recording: return "无法读取这次录音，请重试。"
        case .length: return "录音太短，请按住后再说。"
        }
    }
}

@MainActor
final class PhoneRecorder {
    private var recorder: AVAudioRecorder?
    private var file: URL?

    func start() throws {
        discard()
        let session = AVAudioSession.sharedInstance()
        try session.setCategory(.record, mode: .default)
        try session.setActive(true)
        let url = FileManager.default.temporaryDirectory.appendingPathComponent(UUID().uuidString + ".wav")
        file = url
        do {
            let settings: [String: Any] = [
                AVFormatIDKey: kAudioFormatLinearPCM, AVSampleRateKey: 16000,
                AVNumberOfChannelsKey: 1, AVLinearPCMBitDepthKey: 16,
                AVLinearPCMIsBigEndianKey: false, AVLinearPCMIsFloatKey: false
            ]
            let active = try AVAudioRecorder(url: url, settings: settings)
            guard active.record(forDuration: 15) else { throw RecordingError.recording }
            recorder = active
        } catch {
            discard()
            throw error
        }
    }

    func stop() throws -> Data {
        guard let url = file else { throw RecordingError.recording }
        recorder?.stop()
        recorder = nil
        defer { discard() }
        let audio = try AVAudioFile(forReading: url, commonFormat: .pcmFormatInt16, interleaved: false)
        guard audio.processingFormat.sampleRate == 16000, audio.processingFormat.channelCount == 1,
              audio.length >= 3200 else { throw RecordingError.length }
        let frames = AVAudioFrameCount(min(audio.length, 240000))
        guard let buffer = AVAudioPCMBuffer(pcmFormat: audio.processingFormat, frameCapacity: frames) else {
            throw RecordingError.recording
        }
        try audio.read(into: buffer)
        guard let samples = buffer.int16ChannelData?.pointee, buffer.frameLength >= 3200 else {
            throw RecordingError.length
        }
        return Data(bytes: samples, count: Int(buffer.frameLength) * MemoryLayout<Int16>.size)
    }

    func discard() {
        recorder?.stop()
        recorder = nil
        if let file {
            try? FileManager.default.removeItem(at: file)
            self.file = nil
            try? AVAudioSession.sharedInstance().setActive(false, options: .notifyOthersOnDeactivation)
        }
    }
}
