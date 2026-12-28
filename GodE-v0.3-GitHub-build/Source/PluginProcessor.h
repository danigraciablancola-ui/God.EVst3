#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>

class GodEAudioProcessor : public juce::AudioProcessor
{
public:
    static constexpr int sourceCount = 8;
    static constexpr int stepCount = 16;
    GodEAudioProcessor();
    ~GodEAudioProcessor() override = default;

    void prepareToPlay(double, int) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "God.E"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    bool loadSample(int source, const juce::File& file);
    juce::String getSampleName(int source) const;
    void generate();
    void mutate();
    void setSourceLocked(int source, bool locked);
    bool isSourceLocked(int source) const;
    void setEvolutionHeld(bool held) { evolutionHeld.store(held); }
    bool isEvolutionHeld() const { return evolutionHeld.load(); }
    juce::AudioProcessorValueTreeState parameters;

private:
    struct Voice { int source = -1; double position = 0.0, increment = 1.0; int end = 0, age = 0, grainLength = 1; float gain = 0.7f; bool active = false; };
    std::array<juce::AudioBuffer<float>, sourceCount> samples;
    std::array<juce::String, sourceCount> sampleNames;
    std::array<std::array<std::atomic<float>, stepCount>, sourceCount> events;
    std::array<std::array<std::atomic<float>, stepCount>, sourceCount> eventPitch;
    std::array<std::array<std::atomic<float>, stepCount>, sourceCount> microTiming;
    std::array<std::atomic<int>, sourceCount> lastTriggeredStep;
    std::array<std::atomic<float>, sourceCount> sourceRate;
    std::atomic<bool> evolutionHeld { false };
    std::array<std::atomic<bool>, sourceCount> locked;
    std::array<Voice, 64> voices;
    juce::AudioFormatManager formatManager;
    mutable juce::CriticalSection sampleLock;
    juce::CriticalSection randomLock;
    juce::Random random;
    double sampleRate = 44100.0;
    int lastAbsoluteStep = -1;
    int evolutionCounter = 0;
    int lastEvolutionQuarter = -1;

    void triggerSource(int source, float velocity, float fragment, float pitch, float chaos, float grain, float musicalPitch);
    float quantizedMelodyNote(int source, int step, int previousNote, int root, int scale);
    void generateInternal(bool keepIdentity, float amount);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GodEAudioProcessor)
};
