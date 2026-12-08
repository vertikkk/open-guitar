
#include <juce_audio_devices/juce_audio_devices.h>

#include <atomic>
#include <chrono>
#include <cmath>
#include <csignal>
#include <iostream>
#include <thread>

namespace
{
    volatile std::sig_atomic_t shutdownRequested = 0;

    void requestShutdown(int)
    {
        shutdownRequested = 1;
    }
}

class GuitarAudio final : public juce::AudioIODeviceCallback
{
public:
    void audioDeviceAboutToStart(juce::AudioIODevice* device) override
    {
        if (device != nullptr)
        {
            std::cout << "Audio device started\n";
            std::cout << "Sample rate: " << device->getCurrentSampleRate() << '\n';
        }
    }

    void audioDeviceStopped() override
    {
        std::cout << "Audio device stopped\n";
    }

    void audioDeviceIOCallbackWithContext(
        const float* const* inputChannelData,
        int numInputChannels,
        float* const* outputChannelData,
        int numOutputChannels,
        int numSamples,
        const juce::AudioIODeviceCallbackContext&) override
    {
        if (numSamples <= 0)
            return;

        // 1. Спочатку очищаємо вихідні буфери.
        if (outputChannelData != nullptr)
        {
            for (int channel = 0; channel < numOutputChannels; ++channel)
            {
                if (outputChannelData[channel] != nullptr)
                {
                    juce::FloatVectorOperations::clear(
                        outputChannelData[channel],
                        numSamples
                    );
                }
            }
        }

        if (inputChannelData == nullptr || outputChannelData == nullptr)
            return;

        if (numInputChannels <= 0 || numOutputChannels <= 0)
            return;

        // 2. Перевіряємо перший вхідний канал.
        const float* input = inputChannelData[0];

        if (input == nullptr)
            return;

        // 3. Вимірюємо гучність вхідного сигналу.
        float peak = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            peak = juce::jmax(peak, std::abs(input[i]));
        }

        peakLevel.store(peak, std::memory_order_relaxed);

        // 4. Передаємо сигнал гітари на всі вихідні канали.
        constexpr float gain = 10.0f;

        for (int channel = 0; channel < numOutputChannels; ++channel)
        {
            if (outputChannelData[channel] == nullptr)
                continue;
            for (int i = 0; i < numSamples; ++i){
                const float amplified = input[i] * gain;
                outputChannelData[channel][i] =
                juce::jlimit(-1.0f, 1.0f, amplified);
            }
        
        }
    }

    float getPeakLevel() const noexcept
    {
        return peakLevel.load(std::memory_order_relaxed);
    }

private:
    std::atomic<float> peakLevel { 0.0f };
};

int main()
{
    std::cout << "=========================\n";
    std::cout << "       OPEN GUITAR\n";
    std::cout << "=========================\n\n";

    std::signal(SIGINT, requestShutdown);
    std::signal(SIGTERM, requestShutdown);

    juce::AudioDeviceManager deviceManager;

    // 1 вхідний канал, 2 вихідні канали.
    const auto error = deviceManager.initialise(
        1,
        2,
        nullptr,
        true
    );

    if (error.isNotEmpty())
    {
        std::cerr << "Audio initialization failed: "
                  << error << '\n';

        return 1;
    }

    // Інформація про аудіопристрій.
    auto* device = deviceManager.getCurrentAudioDevice();

    if (device != nullptr)
    {
        std::cout << "Device: "
                  << device->getName() << '\n';

        std::cout << "Sample rate: "
                  << device->getCurrentSampleRate() << '\n';

        std::cout << "Input channels: "
                  << device->getActiveInputChannels().countNumberOfSetBits()
                  << '\n';

        std::cout << "Output channels: "
                  << device->getActiveOutputChannels().countNumberOfSetBits()
                  << '\n';
    }

    // Створюємо аудіообробник.
    GuitarAudio audioCallback;

    deviceManager.addAudioCallback(&audioCallback);

    std::cout << "\nAudio passthrough running!\n";
    std::cout << "Play your guitar to see input level.\n";
    std::cout << "Press Ctrl+C to stop.\n\n";

    // Основний цикл програми.
    while (shutdownRequested == 0)
    {
        const float peak = audioCallback.getPeakLevel();

        std::cout << "\rInput level: "
                  << peak
                  << "       "
                  << std::flush;

        std::this_thread::sleep_for(
            std::chrono::milliseconds(100)
        );
    }

    // Коректно зупиняємо аудіопристрій.
    std::cout << "\n\nStopping Open Guitar...\n";

    deviceManager.removeAudioCallback(&audioCallback);

    std::cout << "Goodbye!\n";

    return 0;
}
