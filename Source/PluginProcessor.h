#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <vector>

inline const char* kNames[12] = {"C","Db","D","Eb","E","F","F#","G","Ab","A","Bb","B"};
inline const char* kVN[12]    = {"DO","RE GIÁNG","RE","MI GIÁNG","MI","FA","FA THĂNG","SOL","LA GIÁNG","LA","SI GIÁNG","SI"};

class KDProcessor : public juce::AudioProcessor
{
public:
    KDProcessor();
    void prepareToPlay (double sr, int) override { sampleRate = sr; clearState(); }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        return l.getMainOutputChannelSet() == l.getMainInputChannelSet()
            && ! l.getMainOutputChannelSet().isDisabled();
    }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "ptKeyDetect Lite"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}

    void resetDetection() { resetReq = true; key = -1; conf = 0; }

    // 0..11 = major (tonic), 12..23 = minor (tonic + 12), -1 = unknown
    std::atomic<int>   key { -1 };
    std::atomic<float> conf { 0.f };
    std::atomic<float> level { 0.f };
    std::atomic<bool>  signal { false }, locked { false };

private:
    void clearState();
    void analyse();

    static constexpr int order = 13, N = 1 << order;
    juce::dsp::FFT fft { order };
    juce::dsp::WindowingFunction<float> win { (size_t) N, juce::dsp::WindowingFunction<float>::hann };
    std::vector<float> fifo = std::vector<float> (N, 0.f), work = std::vector<float> (2 * N, 0.f);
    int pos = 0;
    double sampleRate = 44100.0;
    float chroma[12] {};
    bool haveChroma = false;
    std::atomic<bool> resetReq { false };
};
