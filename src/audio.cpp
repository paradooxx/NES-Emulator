#include <sound/audio.h>
#include <iostream>
#include <algorithm>

Audio::Audio()
{
}

Audio::~Audio()
{
    cleanup();
}

bool Audio::init(int sampleRate, int bufferSize)
{
    this->sampleRate = sampleRate;

    // Ensure SDL audio subsystem is active
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0)
    {
        std::cerr << "Failed to initialize SDL audio: " << SDL_GetError() << std::endl;
        return false;
    }

    SDL_AudioSpec desired, obtained;
    SDL_zero(desired);
    desired.freq = sampleRate;
    desired.format = AUDIO_F32SYS; // 32-bit float
    desired.channels = 1;          // Mono output for NES
    desired.samples = bufferSize;
    desired.callback = nullptr;    // Using SDL_QueueAudio

    deviceId = SDL_OpenAudioDevice(nullptr, 0, &desired, &obtained, 0);
    if (deviceId == 0)
    {
        std::cerr << "Failed to open audio device: " << SDL_GetError() << std::endl;
        return false;
    }

    // Start playback immediately
    SDL_PauseAudioDevice(deviceId, 0);
    return true;
}

void Audio::cleanup()
{
    if (deviceId != 0)
    {
        SDL_CloseAudioDevice(deviceId);
        deviceId = 0;
    }
}

void Audio::queueSamples(const float* samples, size_t count)
{
    if (deviceId == 0 || samples == nullptr || count == 0)
        return;

    // Prevent audio queue from growing too large (which causes lag).
    // Max buffer: ~100 ms of audio (4410 samples at 44.1 kHz).
    uint32_t queuedBytes = SDL_GetQueuedAudioSize(deviceId);
    uint32_t maxQueuedBytes = (sampleRate / 10) * sizeof(float);

    if (queuedBytes > maxQueuedBytes)
    {
        // Skip queueing this batch to let the audio catch up
        return;
    }

    if (masterVolume >= 0.999f)
    {
        SDL_QueueAudio(deviceId, samples, count * sizeof(float));
    }
    else
    {
        // Apply master volume scaling
        std::vector<float> scaled(count);
        for (size_t i = 0; i < count; i++)
        {
            scaled[i] = samples[i] * masterVolume;
        }
        SDL_QueueAudio(deviceId, scaled.data(), count * sizeof(float));
    }
}

void Audio::queueSamples(const std::vector<float>& samples)
{
    queueSamples(samples.data(), samples.size());
}

void Audio::pause(bool paused)
{
    if (deviceId != 0)
    {
        SDL_PauseAudioDevice(deviceId, paused ? 1 : 0);
    }
}

void Audio::clear()
{
    if (deviceId != 0)
    {
        SDL_ClearQueuedAudio(deviceId);
    }
}

void Audio::setVolume(float vol)
{
    masterVolume = std::max(0.0f, std::min(1.0f, vol));
}
