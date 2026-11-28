#pragma once

#include <vector>
#include <cstdint>
#include <SDL2/SDL.h>

class Audio
{
public:
    Audio();
    ~Audio();

    bool init(int sampleRate = 44100, int bufferSize = 1024);
    void cleanup();

    void queueSamples(const float* samples, size_t count);
    void queueSamples(const std::vector<float>& samples);

    void pause(bool paused);
    void clear();

    bool isInitialized() const { return deviceId != 0; }
    void setVolume(float vol);
    float getVolume() const { return masterVolume; }

private:
    SDL_AudioDeviceID deviceId = 0;
    int sampleRate = 44100;
    float masterVolume = 0.8f;
};
