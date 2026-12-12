#pragma once

#include <glm/glm.hpp>

#include <memory>

enum class SoundCue {
    StepLeft,
    StepRight,
    Boundary,
    Flashlight,
    Horror,
    Wheelchair,
    Metal,
    Monitor,
    SeatCreak,
    Count
};

class SoundEffects {
public:
    SoundEffects();
    ~SoundEffects();

    void init();
    void setListener(glm::vec3 position, glm::vec3 forward);
    void play(SoundCue cue);
    void playAt(SoundCue cue, glm::vec3 position);
    void stop(SoundCue cue);
    void stopInteractions();

    // Looping horror music (assets/audio/horror_music.mp3), streamed from disk.
    // start fades it in from the beginning, stop fades it out. If the file is
    // missing the game just runs without it.
    void startHorrorMusic();
    void stopHorrorMusic();

private:
    struct Backend;
    std::unique_ptr<Backend> m_backend;

    void start(SoundCue cue, const glm::vec3* position);
};
