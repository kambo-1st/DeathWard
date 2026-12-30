#include "audio/AudioSystem.hpp"
#include "platform/Assets.hpp"
#include "platform/Browser.hpp"
#include <fstream>

namespace dw {
namespace {
struct Clip {
    const char *name;
    int variants;
    float gain, cooldown;
};
// raylib 5.5 applies a gain of 0.6875 per channel at centre. The Dust Devils
// mono oscillator plays at unity in both channels.
constexpr std::array<Clip, size_t(AudioCueKind::Count)> Clips{{{"canyon-shot", 1, 1.f / .6875f, .045f},
                                                               {"stone", 3, .38f, .035f},
                                                               {"flesh", 3, .4f, .035f},
                                                               {"hurt", 1, .85f, .12f},
                                                               {"dodge", 1, .6f, .1f},
                                                               {"enemy_death", 1, .5f, .06f},
                                                               {"player_death", 1, .9f, .4f},
                                                               {"warning", 1, .45f, .09f},
                                                               {"explosion", 1, .65f, .08f},
                                                               {"pickup", 1, .7f, .08f},
                                                               {"clear", 1, .7f, .2f},
                                                               {"door", 1, .45f, .15f},
                                                               {"ui", 1, .55f, .055f},
                                                               {"test", 1, .7f, .25f},
                                                               {"step_gravel", 3, .5f, .16f},
                                                               {"step_wood", 3, .45f, .16f},
                                                               {"step_mine", 3, .5f, .16f},
                                                               {"revolver", 1, .45f, .07f},
                                                               {"monster_attack", 1, .45f, .07f},
                                                               {"step_wood_0", 1, .64f, .08f},
                                                               {"ui", 1, .44f, .08f}}};
constexpr std::array<const char *, 4> AmbienceNames{"town", "frontier", "canyon", "mine"};
float volume(float value) {
    return std::isfinite(value) ? std::clamp(value, 0.f, 1.f) : 0.f;
}
// scripts/canyon-shot-reference.mjs renders the original Web Audio graph.
// Load the float samples directly. raylib's WAV decoder rounds them to 16 bits.
Sound loadPlayerShot(const std::filesystem::path &directory, unsigned deviceRate) {
    const unsigned rate = deviceRate == 44100 ? 44100 : 48000;
    const unsigned frames = rate * 11 / 100;
    std::vector<float> pcm(frames);
    const auto name = std::string(Clips[size_t(AudioCueKind::Shot)].name) + "-" + std::to_string(rate) + ".f32";
    std::ifstream input(directory / name, std::ios::binary);
    if (!input.read(reinterpret_cast<char *>(pcm.data()), frames * sizeof(float)) ||
        input.peek() != std::char_traits<char>::eof() ||
        !std::all_of(pcm.begin(), pcm.end(), [](float v) { return std::isfinite(v) && std::abs(v) <= 1; }))
        return {};
    // Flush one frame of pitch-converter lookahead, even at unity.
    // raylib 5.5 divides the buffer into equal halves. An odd last
    // frame at a device block boundary would be skipped as a third half.
    const unsigned padded = frames + (frames % 2 == 0 ? 2 : 1);
    pcm.resize(padded, 0.f);
    return LoadSoundFromWave(Wave{padded, rate, 32, 1, pcm.data()});
}
void limitMix(void *buffer, unsigned int frames) {
    // raylib's mixer is interleaved float stereo. No allocation or game access on this thread.
    auto *samples = static_cast<float *>(buffer);
    for (size_t i = 0; i < size_t(frames) * 2; ++i)
        samples[i] = std::isfinite(samples[i]) ? .95f * std::tanh(samples[i] / .95f) : 0;
}
} // namespace
AudioSpatial spatialAudio(Vector3 source, Vector3 listener, const Camera3D &camera) {
    const auto delta = sub(source, listener);
    const float range = std::sqrt(delta.x * delta.x + delta.z * delta.z);
    const auto forward = unit({camera.target.x - camera.position.x, 0, camera.target.z - camera.position.z});
    const Vector3 right{-forward.z, 0, forward.x};
    const float side = dot(delta, right) / std::max(5.f, range);
    // In pinned raylib 5.5, pan=1 feeds the left channel, pan=0 the right.
    return {std::pow(std::clamp(1.f - range / 55.f, 0.f, 1.f), 1.5f),
            std::clamp(.5f - side * .42f, .08f, .92f)};
}
AudioSettings loadAudioSettings(const std::filesystem::path &file) {
    AudioSettings settings, parsed;
    std::ifstream input(file);
    std::string version;
    int muted = 0;
    if (!(input >> version >> parsed.master >> parsed.effects >> parsed.ambience >> muted))
        return settings;
    if (version == "DW_AUDIO_2") {
        if (!(input >> parsed.music))
            return settings;
    } else if (version != "DW_AUDIO_1")
        return settings;
    if (std::isfinite(parsed.master) && std::isfinite(parsed.effects) && std::isfinite(parsed.ambience) &&
        std::isfinite(parsed.music) && (muted == 0 || muted == 1))
        settings = {volume(parsed.master), volume(parsed.effects), volume(parsed.ambience), muted != 0,
                    volume(parsed.music)};
    return settings;
}
bool saveAudioSettings(const std::filesystem::path &file, const AudioSettings &settings) {
    if (file.empty())
        return true;
    std::error_code error;
    if (!file.parent_path().empty())
        std::filesystem::create_directories(file.parent_path(), error);
    if (error)
        return false;
    std::ofstream output(file);
    output << "DW_AUDIO_2\n"
           << volume(settings.master) << ' ' << volume(settings.effects) << ' ' << volume(settings.ambience)
           << ' ' << int(settings.muted) << ' ' << volume(settings.music) << '\n';
    output.close();
    if (output)
        persistBrowserFiles();
    return bool(output);
}
std::filesystem::path AudioSystem::assetDirectory() {
    const auto packaged = std::filesystem::path(GetApplicationDirectory()) / "assets/audio";
    if (std::filesystem::exists(packaged / "revolver.wav"))
        return packaged;
#ifdef DEATHWARD_ASSET_DIR
    return sourceAssetDirectory() / "audio";
#else
    return "assets/audio";
#endif
}
AudioSystem::~AudioSystem() {
    unload();
}
AudioStatus AudioSystem::initialize(bool enabled, const std::filesystem::path &directory) {
    if (!enabled)
        return AudioStatus::Disabled;
    if (attempted_)
        return ready_ ? AudioStatus::Ready : AudioStatus::Unavailable;
    attempted_ = true;
    InitAudioDevice();
    if (!IsAudioDeviceReady()) {
        TraceLog(LOG_WARNING, "AUDIO: No playback device; continuing silently");
        return AudioStatus::Unavailable;
    }
    ready_ = true;
    SetMasterVolume(0);
    AttachAudioMixedProcessor(limitMix);
    bool complete = true;
    for (size_t i = 0; i < Clips.size(); ++i) {
        if (i == size_t(AudioCueKind::Shot))
            continue;
        const auto &clip = Clips[i];
        sounds_[i].reserve(size_t(clip.variants));
        for (int n = 0; n < clip.variants; ++n) {
            const auto name =
                std::string(clip.name) + (clip.variants > 1 ? "_" + std::to_string(n) : "") + ".wav";
            auto sound = LoadSound((directory / name).string().c_str());
            if (IsSoundValid(sound))
                sounds_[i].push_back(sound);
            else
                complete = false;
        }
    }
    if (complete) {
        // Loaded sounds expose the mixer's actual device rate. Keep the
        // regular enemy cue, its variants and the audio RNG stream unchanged.
        const auto rate = sounds_[size_t(AudioCueKind::EnemyShot)].front().stream.sampleRate;
        auto sound = loadPlayerShot(directory, rate);
        if (IsSoundValid(sound))
            sounds_[size_t(AudioCueKind::Shot)].push_back(sound);
        else
            complete = false;
        // Dust Devils ambience(): short noise pops with a 68 ms
        // exponential decay. Keep this stream separate from combat audio.
        std::vector<float> noise(rate*80/1000);
        for(auto &pop:embers_) {
            for(size_t n=0;n<noise.size();++n)
                noise[n]=fireRandom_.real(-1,1)*std::pow(.0001f/.017f,float(n)/(.068f*rate));
            pop=LoadSoundFromWave({unsigned(noise.size()),rate,32,1,noise.data()});
        }
    }
    // Two-second stream halves cover brief scene-loading stalls. This only prebuffers
    // ambient PCM; it does not change the playback device or one-shot sound latency.
    SetAudioStreamBufferSizeDefault(88200);
    for (size_t i = 0; i < ambience_.size(); ++i) {
        ambience_[i] =
            LoadMusicStream((directory / (std::string(AmbienceNames[i]) + ".ogg")).string().c_str());
        ambience_[i].looping = true;
        if (!IsMusicValid(ambience_[i]))
            complete = false;
    }
    if (!complete) {
        TraceLog(LOG_WARNING, "AUDIO: Incomplete sound pack; continuing silently");
        unload();
        attempted_ = true;
        return AudioStatus::Unavailable;
    }
    music_.load(directory / "music");
    return AudioStatus::Ready;
}
void AudioSystem::stopVoices() {
    for (auto &voice : voices_)
        if (voice.source)
            StopSound(voice.alias);
}
size_t AudioSystem::activeVoices() const {
    return size_t(std::count_if(voices_.begin(), voices_.end(),
                                [](const auto &v) { return v.source && IsSoundPlaying(v.alias); }));
}
void AudioSystem::play(AudioCue cue, bool positional, const AudioFrame &frame,
                       const AudioSettings &settings) {
    const size_t index = size_t(cue.kind);
    const auto &clip = Clips[index];
    const bool playerTone = cue.kind == AudioCueKind::Shot;
    if (playerTone)
        positional = false; // The source tone stays centred while the player moves.
    const auto spatial =
        positional ? spatialAudio(cue.position, frame.player, frame.camera) : AudioSpatial{1, .5f};
    if (time_ < nextCue_[index] || spatial.gain < .01f || volume(settings.effects) <= 0) {
        ++suppressed_;
        return;
    }
    auto voice = std::find_if(voices_.begin(), voices_.end(),
                              [](const auto &v) { return !v.source || !IsSoundPlaying(v.alias); });
    if (voice == voices_.end()) {
        voice = std::min_element(voices_.begin(), voices_.end(), [](const auto &a, const auto &b) {
            const int ap = audioPriority(a.cue.kind), bp = audioPriority(b.cue.kind);
            return ap == bp ? a.started < b.started : ap < bp;
        });
        if (audioPriority(voice->cue.kind) >= audioPriority(cue.kind)) {
            ++suppressed_;
            return;
        }
    }
    const auto *source = &sounds_[index][random_.bounded(uint32_t(sounds_[index].size()))];
    if (voice->source)
        StopSound(voice->alias);
    if (voice->source != source) {
        if (voice->source)
            UnloadSoundAlias(voice->alias);
        voice->alias = LoadSoundAlias(*source);
        voice->source = source;
    }
    voice->cue = cue;
    voice->gain = clip.gain;
    voice->positional = positional;
    voice->started = time_;
    SetSoundVolume(voice->alias, voice->gain * spatial.gain * volume(settings.effects));
    SetSoundPan(voice->alias, spatial.pan);
    const bool tune = cue.kind == AudioCueKind::Pickup || cue.kind == AudioCueKind::RoomClear ||
                      cue.kind == AudioCueKind::Test;
    const bool gunshot = cue.kind == AudioCueKind::Shot || cue.kind == AudioCueKind::EnemyShot;
    // Keep consuming the shot's pitch draw so later effects keep their variants.
    const float pitch = tune ? 1.f : gunshot ? random_.real(.98f, 1.02f) : random_.real(.94f, 1.06f);
    // A close wooden shutter and a lighter, distant reply. Keep the two counts distinct.
    SetSoundPitch(voice->alias, cue.kind==AudioCueKind::Shutter ? 1.45f :
                  cue.kind==AudioCueKind::SignalReply ? 1.22f : playerTone ? 1.f : pitch);
    PlaySound(voice->alias);
    nextCue_[index] = time_ + clip.cooldown;
    ++played_;
}
void AudioSystem::update(const AudioFrame &frame, const AudioSettings &settings,
                         std::span<const AudioCue> world, std::span<const AudioCue> ui) {
    if (!ready_)
        return;
    const float dt = std::clamp(frame.dt, 0.f, .1f);
    time_ += dt;
    const bool muted = settings.muted || volume(settings.master) <= 0;
    const bool changed = !haveFrame_ || frame.context != context_ || frame.room != room_;
    if (changed || (frame.paused && !paused_) || (muted && !muted_)) {
        stopVoices();
        nextCue_.fill(0);
        stepDistance_ = 0;
    }
    SetMasterVolume(muted ? 0 : volume(settings.master));
    music_.update(frame.music, frame.context, dt, frame.paused, settings);
    const float heat=muted || frame.paused ? 0 : frame.fireHeat*volume(settings.ambience);
    if(changed || heat<=0)fireClock_=0;
    if(heat>0)fireClock_+=dt;
    // Sample at the reference 60 Hz even on uncapped development builds.
    while(fireClock_>=Tick) {
        fireClock_-=Tick;
        if(fireRandom_.real(0,1)<.14f) {
            auto &pop=embers_[fireRandom_.bounded(embers_.size())];
            if(IsSoundValid(pop)) {
                SetSoundVolume(pop,.06f*heat);
                PlaySound(pop);
            }
        }
    }
    for(auto pop:embers_)if(IsSoundValid(pop)&&IsSoundPlaying(pop)) {
        if(heat<=0)StopSound(pop);
        else SetSoundVolume(pop,.06f*heat);
    }
    for (size_t i = 0; i < ambience_.size(); ++i) {
        const float target = i == size_t(frame.environment) && !muted ? 1.f : 0.f;
        ambienceGain_[i] += (target - ambienceGain_[i]) * (1 - std::exp(-dt * 2.5f));
        if (ambienceGain_[i] < .002f && target == 0) {
            ambienceGain_[i] = 0;
            if (IsMusicStreamPlaying(ambience_[i]))
                StopMusicStream(ambience_[i]);
        } else {
            SetMusicVolume(ambience_[i],
                           volume(settings.ambience) * ambienceGain_[i] * (frame.paused ? .2f : 1.f));
            if (!IsMusicStreamPlaying(ambience_[i]))
                PlayMusicStream(ambience_[i]);
            UpdateMusicStream(ambience_[i]);
        }
    }
    for (auto &voice : voices_) {
        if (!voice.source || !IsSoundPlaying(voice.alias))
            continue;
        const auto spatial = voice.positional ? spatialAudio(voice.cue.position, frame.player, frame.camera)
                                              : AudioSpatial{1, .5f};
        SetSoundPan(voice.alias, spatial.pan);
        SetSoundVolume(voice.alias, voice.gain * spatial.gain * volume(settings.effects));
    }
    if (!muted) {
        // Highest-priority cues enter the pool first during a chain reaction.
        for (int priority = 5; priority >= 1; --priority) {
            for (const auto &cue : world)
                if ((!frame.paused || cue.kind == AudioCueKind::PlayerDeath) &&
                    audioPriority(cue.kind) == priority)
                    play(cue, true, frame, settings);
            for (const auto &cue : ui)
                if (audioPriority(cue.kind) == priority)
                    play(cue, false, frame, settings);
        }
        const float travel = distance(frame.player, lastPosition_);
        if (!changed && !frame.paused && frame.footsteps && travel > .001f && travel < 3) {
            stepDistance_ += travel;
            if (stepDistance_ >= 1.6f) {
                stepDistance_ = std::fmod(stepDistance_, 1.6f);
                const auto kind = frame.environment == AudioEnvironment::Canyon ? AudioCueKind::StepGravel
                                  : frame.environment == AudioEnvironment::Mine ? AudioCueKind::StepMine
                                                                                : AudioCueKind::StepWood;
                play({kind, frame.player}, false, frame, settings);
            }
        } else
            stepDistance_ = 0;
    }
    lastPosition_ = frame.player;
    context_ = frame.context;
    room_ = frame.room;
    paused_ = frame.paused;
    muted_ = muted;
    haveFrame_ = true;
}
void AudioSystem::unload() {
    if (ready_) {
        music_.unload();
        for(auto pop:embers_)if(IsSoundValid(pop))UnloadSound(pop);
        stopVoices();
        for (auto &voice : voices_)
            if (voice.source)
                UnloadSoundAlias(voice.alias);
        for (auto &clips : sounds_)
            for (auto sound : clips)
                UnloadSound(sound);
        for (auto music : ambience_)
            if (IsMusicValid(music))
                UnloadMusicStream(music);
        DetachAudioMixedProcessor(limitMix);
        CloseAudioDevice();
    }
    for (auto &clips : sounds_)
        clips.clear();
    voices_ = {};
    ambience_ = {};
    ambienceGain_ = {};
    embers_={};
    fireClock_=0;
    nextCue_ = {};
    ready_ = attempted_ = haveFrame_ = paused_ = muted_ = false;
    stepDistance_ = 0;
    time_ = 0;
}
} // namespace dw
