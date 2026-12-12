#include "audio/SoundEffects.h"

#include "core/Paths.h"

// Decoding stays ON: the horror music is an MP3 file (miniaudio has a
// built-in MP3 decoder). The short effects are still generated in code.
#define MA_NO_ENCODING
#define MA_NO_GENERATION
#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <vector>

namespace {
constexpr unsigned SAMPLE_RATE = 48000;
constexpr double PI = 3.14159265358979323846;
constexpr std::size_t CUE_COUNT = static_cast<std::size_t>(SoundCue::Count);

const char* const HORROR_MUSIC_FILE = "audio/horror_music.mp3"; // relative to assets/
// The recording itself is very quiet (peaks ~0.18 of full scale, measured),
// so it is boosted ~4x (+12 dB): loud parts then peak around 0.75, no clipping.
constexpr float HORROR_MUSIC_VOLUME = 4.0f;
constexpr double HORROR_MUSIC_START_SECONDS = 1.0; // the file begins with 1 s of silence
constexpr ma_uint64 HORROR_MUSIC_FADE_IN_MS = 800;
constexpr ma_uint64 HORROR_MUSIC_FADE_OUT_MS = 1200;

struct Recipe {
    double length;
    float gain;
    bool positional;
};

constexpr std::array<Recipe, CUE_COUNT> RECIPES{{
    {0.16, 0.78f, false}, // left shoe
    {0.16, 0.78f, false}, // right shoe
    {0.28, 0.78f, false}, // wall thud
    {0.12, 0.85f, false}, // flashlight click
    {1.52, 0.83f, false}, // horror sting
    {0.72, 0.78f, true},  // rusty wheel
    {0.59, 0.65f, true},  // metal rattle
    {0.42, 0.62f, true},  // monitor beeps
    {0.63, 0.69f, true},  // bench creak
}};

double tone(double cycles)
{
    return std::sin(2.0 * PI * cycles);
}

double impact(double time, double decay)
{
    return time < 0.0 ? 0.0 : std::min(1.0, time / 0.002) * std::exp(-decay * time);
}

double beep(double time, double frequency)
{
    constexpr double length = 0.115;
    if (time < 0.0 || time >= length) {
        return 0.0;
    }
    const double envelope = std::min({1.0, time / 0.008, (length - time) / 0.025});
    return envelope * (0.38 * tone(frequency * time) + 0.07 * tone(2.0 * frequency * time));
}

double waveform(SoundCue cue, double t, double noise, double softNoise)
{
    switch (cue) {
    case SoundCue::StepLeft:
    case SoundCue::StepRight: {
        const double heel = cue == SoundCue::StepLeft ? 115.0 : 137.0;
        return impact(t, 38.0) * (0.43 * tone(t * (heel - 120.0 * t)) + 0.62 * softNoise) +
               0.54 * noise * impact(t - 0.034, 47.0) +
               0.19 * noise * impact(t - 0.071, 29.0);
    }
    case SoundCue::Boundary:
        return impact(t, 19.0) * (0.72 * tone(t * (84.0 - 65.0 * t)) + 0.40 * softNoise);
    case SoundCue::Flashlight:
        return impact(t, 115.0) * (0.64 * noise + 0.28 * tone(1670.0 * t)) +
               impact(t - 0.043, 155.0) * (0.34 * noise + 0.20 * tone(2380.0 * t));
    case SoundCue::Horror: {
        const double electrical = noise * (0.55 + 0.45 * tone(58.0 * t)) *
                                  (0.37 * impact(t, 5.4) + 0.28 * impact(t - 0.17, 14.0));
        const double bass = (0.52 * tone(t * (71.0 - 12.0 * t)) + 0.22 * tone(95.0 * t)) *
                            impact(t - 0.026, 2.7);
        return electrical + bass;
    }
    case SoundCue::Wheelchair: {
        const double axle = std::pow(std::abs(tone(3.9 * t)), 2.0) * impact(t - 0.028, 2.8);
        return axle * (0.28 * tone(655.0 * t + 9.0 * tone(2.6 * t)) +
                       0.14 * tone(1130.0 * t + 5.0 * tone(4.3 * t)) + 0.34 * softNoise) +
               0.22 * noise * impact(t - 0.031, 36.0);
    }
    case SoundCue::Metal: {
        const double clanks = impact(t, 23.0) + 0.54 * impact(t - 0.108, 19.0) +
                              0.48 * impact(t - 0.207, 22.0);
        return clanks * (0.28 * tone(532.0 * t) + 0.20 * tone(1096.0 * t) +
                         0.14 * tone(2170.0 * t) + 0.24 * noise);
    }
    case SoundCue::Monitor:
        return beep(t, 860.0) + 0.82 * beep(t - 0.165, 1070.0);
    case SoundCue::SeatCreak: {
        const double stress = std::abs(tone(3.3 * t)) * impact(t, 4.0);
        return stress * (0.36 * tone(242.0 * t + 7.0 * tone(2.1 * t)) +
                         0.27 * tone(573.0 * t + 5.0 * tone(3.0 * t)) + 0.34 * softNoise);
    }
    case SoundCue::Count:
        return 0.0;
    }
    return 0.0;
}

// Generate the original effects once, before starting any voices.
std::vector<float> makeSamples(SoundCue cue, double duration)
{
    std::vector<float> samples(static_cast<std::size_t>(duration * SAMPLE_RATE));
    std::uint32_t random = 7331u + 719u * static_cast<unsigned>(cue);
    double softNoise = 0.0;
    for (std::size_t i = 0; i < samples.size(); ++i) {
        random = 1664525u * random + 1013904223u;
        const double noise = static_cast<double>(random >> 8) / 8388608.0 - 1.0;
        softNoise += 0.14 * (noise - softNoise);
        const double t = static_cast<double>(i) / SAMPLE_RATE;
        const double tail = std::clamp((duration - t) / 0.025, 0.0, 1.0);
        samples[i] = static_cast<float>(std::clamp(waveform(cue, t, noise, softNoise) * tail,
                                                   -0.90, 0.90));
    }
    return samples;
}
} // namespace

struct SoundEffects::Backend {
    struct Voice {
        std::vector<float> samples;
        ma_audio_buffer buffer{};
        ma_sound sound{};
        bool bufferReady = false;
        bool soundReady = false;
    };

    ma_engine engine{};
    std::array<Voice, CUE_COUNT> voices;
    ma_sound music{};          // horror music, streamed from the MP3 file
    bool musicReady = false;
    bool ready = false;

    ~Backend()
    {
        if (musicReady) ma_sound_uninit(&music);
        for (auto& voice : voices) {
            if (voice.soundReady) ma_sound_uninit(&voice.sound);
            if (voice.bufferReady) ma_audio_buffer_uninit(&voice.buffer);
        }
        if (ready) ma_engine_uninit(&engine);
    }
};

SoundEffects::SoundEffects() = default;
SoundEffects::~SoundEffects() = default;

void SoundEffects::init()
{
    if (m_backend) return;

    auto backend = std::make_unique<Backend>();
    ma_engine_config engineConfig = ma_engine_config_init();
    engineConfig.sampleRate = SAMPLE_RATE;
    if (ma_engine_init(&engineConfig, &backend->engine) != MA_SUCCESS) {
        std::cerr << "[Audio] No playback device available. Continuing without sound.\n";
        return;
    }
    backend->ready = true;

    for (std::size_t i = 0; i < RECIPES.size(); ++i) {
        auto& voice = backend->voices[i];
        const Recipe& recipe = RECIPES[i];
        voice.samples = makeSamples(static_cast<SoundCue>(i), recipe.length);
        auto buffer = ma_audio_buffer_config_init(ma_format_f32, 1, voice.samples.size(),
                                                  voice.samples.data(), nullptr);
        buffer.sampleRate = SAMPLE_RATE;
        if (ma_audio_buffer_init(&buffer, &voice.buffer) != MA_SUCCESS) {
            std::cerr << "[Audio] Could not prepare the effects. Continuing without sound.\n";
            return;
        }
        voice.bufferReady = true;
        const ma_uint32 flags = recipe.positional ? 0 : MA_SOUND_FLAG_NO_SPATIALIZATION;
        if (ma_sound_init_from_data_source(&backend->engine, &voice.buffer, flags, nullptr,
                                           &voice.sound) != MA_SUCCESS) {
            std::cerr << "[Audio] Could not initialize the effects. Continuing without sound.\n";
            return;
        }
        voice.soundReady = true;
        ma_sound_set_volume(&voice.sound, recipe.gain);
        if (recipe.positional) {
            ma_sound_set_min_distance(&voice.sound, 1.25f);
            ma_sound_set_rolloff(&voice.sound, 0.7f);
        }
    }
    ma_sound_set_pan(&backend->voices[static_cast<std::size_t>(SoundCue::StepLeft)].sound, -0.12f);
    ma_sound_set_pan(&backend->voices[static_cast<std::size_t>(SoundCue::StepRight)].sound, 0.12f);

    // Horror music: streamed (not loaded into memory at once), looping, not 3D.
    const std::string musicPath = Paths::asset(HORROR_MUSIC_FILE);
    if (ma_sound_init_from_file(&backend->engine, musicPath.c_str(),
                                MA_SOUND_FLAG_STREAM | MA_SOUND_FLAG_NO_SPATIALIZATION,
                                nullptr, nullptr, &backend->music) == MA_SUCCESS) {
        backend->musicReady = true;
        ma_sound_set_looping(&backend->music, MA_TRUE);
        ma_sound_set_volume(&backend->music, HORROR_MUSIC_VOLUME);
    } else {
        std::cerr << "[Audio] WARNING: could not load '" << musicPath
                  << "'. Horror mode will play without music.\n";
    }

    m_backend = std::move(backend);
    std::cout << "[Audio] Sound effects ready.\n";
}

void SoundEffects::setListener(glm::vec3 position, glm::vec3 forward)
{
    if (!m_backend) return;
    ma_engine_listener_set_position(&m_backend->engine, 0, position.x, position.y, position.z);
    ma_engine_listener_set_direction(&m_backend->engine, 0, forward.x, forward.y, forward.z);
}

void SoundEffects::play(SoundCue cue)
{
    start(cue, nullptr);
}

void SoundEffects::playAt(SoundCue cue, glm::vec3 position)
{
    start(cue, &position);
}

void SoundEffects::start(SoundCue cue, const glm::vec3* position)
{
    if (!m_backend || cue == SoundCue::Count) return;
    ma_sound& sound = m_backend->voices[static_cast<std::size_t>(cue)].sound;
    ma_sound_stop(&sound);
    if (position) ma_sound_set_position(&sound, position->x, position->y, position->z);
    ma_sound_seek_to_pcm_frame(&sound, 0);
    ma_sound_start(&sound);
}

void SoundEffects::stop(SoundCue cue)
{
    if (!m_backend || cue == SoundCue::Count) return;
    ma_sound_stop(&m_backend->voices[static_cast<std::size_t>(cue)].sound);
}

void SoundEffects::startHorrorMusic()
{
    if (!m_backend || !m_backend->musicReady) return;
    ma_sound& music = m_backend->music;
    // Always from the start of the music (skipping the silent first second).
    ma_uint32 sampleRate = SAMPLE_RATE;
    ma_sound_get_data_format(&music, nullptr, nullptr, &sampleRate, nullptr, 0);
    ma_sound_seek_to_pcm_frame(&music, static_cast<ma_uint64>(HORROR_MUSIC_START_SECONDS * sampleRate));
    ma_sound_set_fade_in_milliseconds(&music, 0.0f, 1.0f, HORROR_MUSIC_FADE_IN_MS);
    ma_sound_start(&music);
    std::cout << "[Audio] Horror music started\n";
}

void SoundEffects::stopHorrorMusic()
{
    if (!m_backend || !m_backend->musicReady) return;
    ma_sound_stop_with_fade_in_milliseconds(&m_backend->music, HORROR_MUSIC_FADE_OUT_MS);
    std::cout << "[Audio] Horror music fading out\n";
}

void SoundEffects::stopInteractions()
{
    for (const SoundCue cue : {SoundCue::Wheelchair, SoundCue::Metal, SoundCue::Monitor,
                               SoundCue::SeatCreak}) {
        stop(cue);
    }
}
