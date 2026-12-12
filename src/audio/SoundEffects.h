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

private:
    struct Backend;
    std::unique_ptr<Backend> m_backend;

    void start(SoundCue cue, const glm::vec3* position);
};
