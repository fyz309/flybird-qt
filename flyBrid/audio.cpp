#include "audio.h"
#include <QFile>
#ifdef Q_OS_WIN
#include <windows.h>
#include <xaudio2.h>

struct Audio::Mixer {
    // 每个音效使用独立声道，快速连按只重新触发扇翅声。
    struct Track {
        QByteArray samples;
        IXAudio2SourceVoice* voice = nullptr;
        void stop() {
            voice->Stop();
            voice->FlushSourceBuffers();
        }
        void start(bool loop) {
            XAUDIO2_BUFFER buffer{};
            buffer.AudioBytes = UINT32(samples.size());
            buffer.pAudioData = reinterpret_cast<const BYTE*>(samples.constData());
            buffer.Flags = XAUDIO2_END_OF_STREAM;
            if (loop) buffer.LoopCount = XAUDIO2_LOOP_INFINITE;
            if (SUCCEEDED(voice->SubmitSourceBuffer(&buffer))) voice->Start();
        }
    } tracks[Count];
    IXAudio2* engine = nullptr;
    IXAudio2MasteringVoice* output = nullptr;
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    bool musicActive = false;

    bool init() {
        if (FAILED(com) && com != RPC_E_CHANGED_MODE) return false;
        if (FAILED(XAudio2Create(&engine, 0, XAUDIO2_DEFAULT_PROCESSOR)) ||
            FAILED(engine->CreateMasteringVoice(&output))) return false;
        // 内嵌的原始 PCM 均为单声道、32 kHz、16 位小端有符号采样。
        const WAVEFORMATEX format{WAVE_FORMAT_PCM, 1, 32000, 64000, 2, 16, 0};
        const char* names[Count] = {"spring", "flap", "score", "hit", "over"};
        for (int i=0; i<Count; ++i) {
            QFile file(QString(":/assets/audio/%1.pcm").arg(names[i]));
            if (!file.open(QIODevice::ReadOnly)) return false;
            auto& track = tracks[i];
            track.samples = file.readAll();
            if (track.samples.isEmpty() || track.samples.size()%2 ||
                FAILED(engine->CreateSourceVoice(&track.voice, &format))) return false;
        }
        return true;
    }
    ~Mixer() {
        for (auto& t : tracks) if (t.voice) t.voice->DestroyVoice();
        if (output) output->DestroyVoice();
        if (engine) engine->Release();
        if (SUCCEEDED(com)) CoUninitialize();
    }
};

Audio::Audio() : mixer(std::make_unique<Mixer>()) {
    if (!mixer->init()) mixer.reset();
}

void Audio::play(Cue cue) {
    if (!mixer) return;
    auto& tracks = mixer->tracks;
    if (cue == Music) {
        for (int i=Flap; i<Count; ++i) tracks[i].stop();
        // 重新开始时接着之前的位置播放，避免短局重复听到同一小节。
        if (!mixer->musicActive) {
            XAUDIO2_VOICE_STATE state{};
            tracks[Music].voice->GetState(&state);
            if (state.BuffersQueued) tracks[Music].voice->Start();
            else tracks[Music].start(true);
            mixer->musicActive = true;
        }
        return;
    }
    if (cue == Hit) {
        tracks[Music].voice->Stop();
        mixer->musicActive = false;
        tracks[Flap].stop();
        tracks[Score].stop();
    }
    if (muted) return;
    tracks[cue].stop();
    tracks[cue].start(false);
}

void Audio::toggleMute() {
    if (!mixer) return;
    muted = !muted;
    mixer->output->SetVolume(muted ? 0.f : 1.f);
    if (muted) for (int i=Flap; i<Count; ++i) mixer->tracks[i].stop();
}

void Audio::stop() {
    if (!mixer) return;
    for (auto& track : mixer->tracks) track.stop();
    mixer->musicActive = false;
}

bool Audio::playing(Cue cue) const {
    if (!mixer || muted || (cue == Music && !mixer->musicActive)) return false;
    XAUDIO2_VOICE_STATE state{};
    mixer->tracks[cue].voice->GetState(&state);
    return state.BuffersQueued > 0;
}
std::uint64_t Audio::samplesPlayed(Cue cue) const {
    if (!mixer) return 0;
    XAUDIO2_VOICE_STATE state{};
    mixer->tracks[cue].voice->GetState(&state);
    return state.SamplesPlayed;
}
#else
struct Audio::Mixer {};
Audio::Audio() = default;
void Audio::play(Cue) {}
void Audio::toggleMute() {}
void Audio::stop() {}
bool Audio::playing(Cue) const { return false; }
std::uint64_t Audio::samplesPlayed(Cue) const { return 0; }
#endif

Audio::~Audio() = default;
bool Audio::available() const { return bool(mixer); }
