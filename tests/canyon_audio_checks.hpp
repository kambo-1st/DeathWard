#pragma once
#include "audio/AudioSystem.hpp"
#include <atomic>
#include <chrono>
#include <fstream>
#include <iostream>
#include <thread>

namespace canyon_audio {
using namespace dw;
using Samples = std::vector<float>;

// Copy the actual stereo mix after the native limiter, before sending silence
// to the device. Only the audio thread appends. Attach/detach hold raylib's lock.
inline std::array<float, 192000> buffer;
inline std::atomic<size_t> framesSeen;
inline void record(void *data, unsigned count) {
    auto *output = static_cast<float *>(data);
    const auto at = framesSeen.load();
    const auto n = std::min<size_t>(count, buffer.size() / 2 - at);
    std::copy_n(output, 2 * n, buffer.data() + 2 * at);
    std::fill_n(output, 2 * count, 0.f);
    framesSeen.store(at + n);
}

inline void require(bool ok, const char *why) {
    if (!ok) throw std::runtime_error(why);
}

inline Samples capture(AudioSystem &system, AudioFrame &frame, AudioCueKind kind, unsigned rate, float effects) {
    AudioSettings settings;
    settings.effects = effects;
    settings.master = 1;
    settings.music = settings.ambience = 0;
    settings.muted = false;
    ++frame.context;
    frame.player = {};
    system.update(frame, settings, {});
    framesSeen = 0;
    AttachAudioMixedProcessor(record);
    // A shot stays centred even when the listener is away from the muzzle.
    const Vector3 position = kind == AudioCueKind::Shot ? Vector3{8, 0, 0} : Vector3{};
    const std::array<AudioCue, 1> event{{{kind, position}}};
    const auto before = system.played();
    system.update(frame, settings, event);
    // Move the listener during the decay. The source player tone is centred.
    if (kind == AudioCueKind::Shot) {
        frame.player.x = 2;
        system.update(frame, settings, {});
    }
    for (int i = 0; i < 250 && framesSeen < rate / 4; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    ++frame.context;
    system.update(frame, settings, {});
    DetachAudioMixedProcessor(record);
    require(system.played() == before + 1, "one voice per cue");
    const auto end = buffer.begin() + 2 * framesSeen.load();
    auto first = std::find_if(buffer.begin(), end, [](float x) { return std::abs(x) > 1e-8f; });
    require(first != end, "silent mixer capture");
    // Discard driver latency. Both channels of the first frame are retained.
    first -= (first - buffer.begin()) % 2;
    const auto count = rate * 14 / 100;
    require(end - first >= 2 * count, "short mixer capture");
    return {first, first + 2 * count};
}

inline void compare(const Samples &mix, const Samples &source, float gain) {
    // Web Audio starts on phase zero. The first non-zero sample is frame 1.
    require(source.front() == 0 && source[1] > 1e-8f, "unexpected reference onset");
    float peakError = 0;
    double sum = 0;
    for (size_t i = 0; i < mix.size(); ++i) {
        const auto frame = i / 2 + 1;
        const float input = frame < source.size() ? gain * source[frame] : 0;
        const float error = std::abs(mix[i] - .95f * std::tanh(input / .95f));
        require(std::isfinite(error), "non-finite sample");
        peakError = std::max(peakError, error);
        sum += double(error) * error;
    }
    std::cout << "TONE effects=" << gain << " peak_error=" << peakError
              << " rms_error=" << std::sqrt(sum / mix.size()) << std::endl;
    require(peakError < 1e-6f, "source oscillator or mixer mismatch");
}

inline void campfire() {
    // Measure real PCM without the environmental bed or score. Replay
    // the same noise seed and compare its peak at each heat step.
    float baseline=0;
    for(int steps:{3,2,1,0}) {
        AudioSystem system;
        require(system.initialize(true)==AudioStatus::Ready,"campfire audio device");
        AudioSettings settings;
        settings.music=settings.effects=0;
        settings.master=settings.ambience=1;
        AudioFrame frame;
        frame.environment=AudioEnvironment::Count;
        frame.music=MusicScene::Silent;
        frame.footsteps=false;
        frame.dt=Tick;
        frame.fireHeat=steps/3.f;
        framesSeen=0;
        AttachAudioMixedProcessor(record);
        for(int i=0;i<60;++i) {
            system.update(frame,settings,{});
            std::this_thread::sleep_for(std::chrono::milliseconds(17));
        }
        frame.fireHeat=0;
        system.update(frame,settings,{});
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        DetachAudioMixedProcessor(record);
        const auto count=2*framesSeen.load();
        require(count>40000,"campfire mixer frames");
        float peak=0;
        for(size_t i=0;i<count;++i)peak=std::max(peak,std::abs(buffer[i]));
        if(steps==3)baseline=peak;
        std::cout<<"CRACKLE steps="<<steps<<" peak="<<peak<<std::endl;
        require(baseline>.001f && (steps?std::abs(peak/baseline-steps/3.f)<.09f:peak==0),
                "crackle volume and silence");
        for(size_t i=count-2000;i<count;++i)require(buffer[i]==0,"no trailing crackle");
    }
    std::cout<<"PASS campfire heat, crackle and silence"<<std::endl;
}

inline void review() {
    std::vector<Samples> original;
    for (bool fromHub : {false, true}) {
        AudioSystem system;
        const auto dir = AudioSystem::assetDirectory();
        require(system.initialize(true) == AudioStatus::Ready, "device and full sound pack required");
        auto probe = LoadSound((dir / "pickup.wav").string().c_str());
        const auto rate = probe.stream.sampleRate;
        UnloadSound(probe);
        require(rate == 44100 || rate == 48000, "comparison needs a 44100 or 48000 Hz device");
        std::cout << "DEVICE " << rate << " fromHub=" << fromHub << std::endl;
        AudioFrame frame;
        frame.camera = {{0, 20, 20}, {}, {0, 1, 0}, 21.6f, CAMERA_ORTHOGRAPHIC};
        frame.dt = .02f;
        frame.music = MusicScene::Silent;
        frame.footsteps = false;
        if (fromHub) {
            frame.environment = AudioEnvironment::Town;
            AudioSettings quiet;
            quiet.ambience = quiet.music = 0;
            system.update(frame, quiet, {});
        }
        frame.environment = AudioEnvironment::Canyon;
        Samples source(rate * 11 / 100);
        std::ifstream file(dir / ("canyon-shot-" + std::to_string(rate) + ".f32"), std::ios::binary);
        require(bool(file.read(reinterpret_cast<char *>(source.data()), source.size() * sizeof(float))),
                "missing source PCM");
        // Interleave control cues after the player shot so changed pitch or
        // variant RNG also changes the following recorded effects.
        for (size_t i = 0; i < size_t(AudioCueKind::Count); ++i) {
            const auto kind = AudioCueKind(i);
            const auto mix = capture(system, frame, kind, rate, 1);
            if (kind == AudioCueKind::Shot) compare(mix, source, 1);
            if (!fromHub) original.push_back(mix);
            else {
                if (original[i] != mix) std::cerr << "DIVERGENCE cue=" << i << std::endl;
                require(original[i] == mix, "hub and direct playback differ");
            }
        }
        compare(capture(system, frame, AudioCueKind::Shot, rate, .35f), source, .35f);
        if (fromHub) {
            frame.camera.projection = CAMERA_PERSPECTIVE;
            frame.environment = AudioEnvironment::Mine;
            compare(capture(system, frame, AudioCueKind::Shot, rate, 1), source, 1);
            compare(capture(system, frame, AudioCueKind::Shot, rate, .35f), source, .35f);
            std::cout << "PASS direct, hub and mine player cue, fixed pitch, decay, stereo, effects gain and "
                      << original.size() - 1 << " identical control cues" << std::endl;
        }
    }
}
} // namespace canyon_audio
