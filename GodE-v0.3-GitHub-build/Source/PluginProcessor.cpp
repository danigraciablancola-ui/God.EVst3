#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
juce::AudioProcessorValueTreeState::ParameterLayout makeParams()
{
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    p.add(std::make_unique<juce::AudioParameterFloat>("density", "Density", juce::NormalisableRange<float>(0.0f, 1.0f), 0.48f));
    p.add(std::make_unique<juce::AudioParameterFloat>("chaos", "Chaos", juce::NormalisableRange<float>(0.0f, 1.0f), 0.28f));
    p.add(std::make_unique<juce::AudioParameterFloat>("groove", "Groove", juce::NormalisableRange<float>(0.0f, 1.0f), 0.58f));
    p.add(std::make_unique<juce::AudioParameterFloat>("fragment", "Fragment", juce::NormalisableRange<float>(0.0f, 1.0f), 0.36f));
    p.add(std::make_unique<juce::AudioParameterFloat>("pitch", "Pitch", juce::NormalisableRange<float>(0.0f, 1.0f), 0.30f));
    p.add(std::make_unique<juce::AudioParameterFloat>("evolve", "Evolve", juce::NormalisableRange<float>(0.0f, 1.0f), 0.0f));
    p.add(std::make_unique<juce::AudioParameterFloat>("grain", "Grain", juce::NormalisableRange<float>(0.0f, 1.0f), 0.42f));
    p.add(std::make_unique<juce::AudioParameterChoice>("root", "Root", juce::StringArray { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" }, 0));
    p.add(std::make_unique<juce::AudioParameterChoice>("scale", "Scale", juce::StringArray { "Dorian", "Minor", "Major", "Mixolydian", "Lydian", "Minor Pent." }, 0));
    p.add(std::make_unique<juce::AudioParameterFloat>("output", "Output", juce::NormalisableRange<float>(0.0f, 1.5f), 0.85f));
    return p;
}
}

GodEAudioProcessor::GodEAudioProcessor()
 : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
   parameters(*this, nullptr, "GodEState", makeParams())
{
    formatManager.registerBasicFormats();
    for (int s = 0; s < sourceCount; ++s) { for (int k = 0; k < stepCount; ++k) { events[(size_t)s][(size_t)k].store(0.0f); eventPitch[(size_t)s][(size_t)k].store(0.0f); microTiming[(size_t)s][(size_t)k].store(0.0f); } locked[(size_t)s].store(false); lastTriggeredStep[(size_t)s].store(-999999); sourceRate[(size_t)s].store(1.0f); }
    generateInternal(false, 1.0f);
}

void GodEAudioProcessor::prepareToPlay(double sr, int) { sampleRate = sr; lastAbsoluteStep = -1; lastEvolutionQuarter = -1; for (auto& step : lastTriggeredStep) step.store(-999999); }
void GodEAudioProcessor::releaseResources() {}
bool GodEAudioProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{ return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono(); }

bool GodEAudioProcessor::loadSample(int source, const juce::File& file)
{
    if (source < 0 || source >= sourceCount || !file.existsAsFile()) return false;
    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
    if (!reader) return false;
    const int length = (int)juce::jmin<int64_t>(reader->lengthInSamples, 4000000);
    juce::AudioBuffer<float> loaded((int)reader->numChannels, length);
    reader->read(&loaded, 0, length, 0, true, true);
    const juce::ScopedLock sl(sampleLock);
    samples[(size_t)source] = std::move(loaded);
    sampleNames[(size_t)source] = file.getFileNameWithoutExtension();
    return true;
}
juce::String GodEAudioProcessor::getSampleName(int source) const
{
    if (source < 0 || source >= sourceCount) return {};
    const juce::ScopedLock sl(sampleLock);
    return sampleNames[(size_t)source].isEmpty() ? "ADD SOURCE +" : sampleNames[(size_t)source];
}
void GodEAudioProcessor::setSourceLocked(int s, bool b) { if (s >= 0 && s < sourceCount) locked[(size_t)s].store(b); }
bool GodEAudioProcessor::isSourceLocked(int s) const { return s >= 0 && s < sourceCount && locked[(size_t)s].load(); }

float GodEAudioProcessor::quantizedMelodyNote(int source, int step, int previousNote, int root, int scale)
{
    static const int scales[6][7] = {
        {0, 2, 3, 5, 7, 9, 10},   // Dorian
        {0, 2, 3, 5, 7, 8, 10},   // Natural minor
        {0, 2, 4, 5, 7, 9, 11},   // Major
        {0, 2, 4, 5, 7, 9, 10},  // Mixolydian
        {0, 2, 4, 6, 7, 9, 11},  // Lydian
        {0, 3, 5, 7, 10, 12, 15} // Minor pentatonic
    };
    const int count = scale == 5 ? 5 : 7;
    const int degree = random.nextInt(count);
    int note = scales[juce::jlimit(0, 5, scale)][degree] + root;
    // Keep most notes in a compact, warm register; occasional octave displacement adds life.
    if (random.nextFloat() < 0.16f) note += random.nextBool() ? 12 : -12;
    if (previousNote >= 0)
    {
        while (note - previousNote > 7) note -= 12;
        while (previousNote - note > 7) note += 12;
        // Phrase endings and downbeats favour stable chord tones.
        if ((step % 4 == 0 || step == 15) && random.nextFloat() < 0.62f)
        {
            const int tonic = root;
            const int third = root + (scale == 1 || scale == 0 || scale == 5 ? 3 : 4);
            const int fifth = root + 7;
            const int seventh = root + (scale == 2 || scale == 4 ? 11 : 10);
            const int ninth = root + 14;
            const int choices[] = { tonic, third, fifth, seventh, ninth, fifth + 12 };
            note = choices[random.nextInt(6)];
            while (note - previousNote > 7) note -= 12;
            while (previousNote - note > 7) note += 12;
        }
    }
    return (float)note;
}

void GodEAudioProcessor::generateInternal(bool keepIdentity, float amount)
{
    const juce::ScopedLock randomGuard(randomLock);
    amount = juce::jlimit(0.0f, 1.0f, amount);
    const int root = (int)parameters.getRawParameterValue("root")->load();
    const int scale = (int)parameters.getRawParameterValue("scale")->load();
    for (int s = 0; s < sourceCount; ++s)
    {
        if (locked[(size_t)s].load()) continue;
        int previousNote = -1;
        static const float rhythmicRatios[] = { 0.5f, 0.6666667f, 0.75f, 1.0f, 1.0f, 1.25f, 1.5f, 1.6666667f, 2.0f };
        if (!keepIdentity || random.nextFloat() < amount)
        {
            const int ratioIndex = (s == 0 || s == 4) ? 3 : random.nextInt(9);
            sourceRate[(size_t)s].store(rhythmicRatios[ratioIndex]);
        }
        for (int step = 0; step < stepCount; ++step)
        {
            const float old = events[(size_t)s][(size_t)step].load();
            const float oldPitch = eventPitch[(size_t)s][(size_t)step].load();
            const float oldMicro = microTiming[(size_t)s][(size_t)step].load();
            // No fixed drum roles: each source has a different rhythmic grammar and density.
            const float pulse = (step % 4 == 0) ? 0.30f : ((step % 2 == 0) ? 0.19f : 0.09f);
            const float sourceBias = 0.04f + (float)((s * 7 + 3) % 9) * 0.018f;
            const float p = juce::jlimit(0.025f, 0.88f, sourceBias + pulse + amount * 0.27f);
            float next = random.nextFloat() < p ? (0.38f + random.nextFloat() * 0.62f) : 0.0f;
            if (keepIdentity && random.nextFloat() > amount) next = old;
            events[(size_t)s][(size_t)step].store(next);

            // Signed offsets produce early/late events rather than merely delaying offbeats.
            const float chaos = parameters.getRawParameterValue("chaos")->load();
            const float groove = parameters.getRawParameterValue("groove")->load();
            float offset = (random.nextFloat() - 0.5f) * (0.08f + chaos * 0.42f);
            if (step % 2 == 1) offset += groove * 0.13f;
            float nextMicro = juce::jlimit(-0.22f, 0.30f, offset);
            if (keepIdentity && random.nextFloat() > amount) nextMicro = oldMicro;
            microTiming[(size_t)s][(size_t)step].store(nextMicro);

            float note = quantizedMelodyNote(s, step, previousNote, root, scale);
            if (random.nextFloat() < 0.12f) note += random.nextBool() ? 12.0f : -12.0f;
            if (keepIdentity && random.nextFloat() > amount) note = oldPitch;
            eventPitch[(size_t)s][(size_t)step].store(note);
            if (next > 0.01f) previousNote = (int)note;
        }
    }
}
void GodEAudioProcessor::generate() { generateInternal(false, 1.0f); }
void GodEAudioProcessor::mutate() { generateInternal(true, 0.34f + parameters.getRawParameterValue("chaos")->load() * 0.46f); }

void GodEAudioProcessor::triggerSource(int source, float velocity, float fragment, float pitch, float chaos, float grain, float musicalPitch)
{
    const auto& src = samples[(size_t)source];
    const int total = src.getNumSamples();
    if (total < 2) return;
    const float window = juce::jlimit(0.025f, 1.0f, 1.0f - fragment * 0.94f);
    const int sliceLength = juce::jmax(64, (int)(total * window));
    const int maxStart = juce::jmax(0, total - sliceLength);
    const int start = maxStart > 0 ? random.nextInt(juce::Range<int>(0, maxStart + 1)) : 0;
    const float randomSemitones = (random.nextFloat() * 2.0f - 1.0f) * (pitch * 7.0f);
    const float semitones = musicalPitch * (0.35f + pitch * 0.65f) + randomSemitones;
    const double rate = std::pow(2.0, semitones / 12.0);
    const bool reverse = random.nextFloat() < chaos * 0.28f;
    const int grainSamples = juce::jlimit(64, sliceLength, (int)(sampleRate * (0.035f + grain * 0.42f)));
    for (auto& v : voices)
        if (!v.active)
        {
            v.source = source; v.increment = reverse ? -rate : rate;
            v.position = reverse ? (double)(start + juce::jmin(sliceLength, grainSamples) - 1) : (double)start;
            v.end = reverse ? start : juce::jmin(total, start + juce::jmin(sliceLength, grainSamples));
            v.age = 0; v.grainLength = juce::jmax(1, (int)(juce::jmin(sliceLength, grainSamples) / juce::jmax(0.25, rate)));
            v.gain = velocity * (0.72f + random.nextFloat() * 0.28f); v.active = true; return;
        }
}

void GodEAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    auto* head = getPlayHead();
    juce::AudioPlayHead::CurrentPositionInfo pos;
    const bool hasPos = head != nullptr && head->getCurrentPosition(pos);
    const double bpm = hasPos && pos.bpm > 0.0 ? pos.bpm : 120.0;
    const double startPpq = hasPos ? pos.ppqPosition : 0.0;
    const bool playing = hasPos && pos.isPlaying;
    const float density = parameters.getRawParameterValue("density")->load();
    const float chaos = parameters.getRawParameterValue("chaos")->load();
    const float fragment = parameters.getRawParameterValue("fragment")->load();
    const float pitch = parameters.getRawParameterValue("pitch")->load();
    const float evolve = parameters.getRawParameterValue("evolve")->load();
    const float grain = parameters.getRawParameterValue("grain")->load();
    const float output = parameters.getRawParameterValue("output")->load();
    const juce::ScopedLock sl(sampleLock);
    const juce::ScopedLock randomGuard(randomLock);

    for (int n = 0; n < buffer.getNumSamples(); ++n)
    {
        if (playing)
        {
            const double ppq = startPpq + (double)n * bpm / (60.0 * sampleRate);
            const double stepPosition = ppq * 4.0;
            for (int source = 0; source < sourceCount; ++source)
            {
                // Each source runs at its own rhythmic ratio, allowing 3:2, triplet and half-time cycles.
                const double localPosition = stepPosition * (double)sourceRate[(size_t)source].load();
                const int baseStep = (int)std::floor(localPosition);
                // Evaluate the current and neighbouring step so signed microtiming can play early.
                const int candidates[2] = { baseStep, baseStep + 1 };
                for (int ci = 0; ci < 2; ++ci)
                {
                    const int absoluteStep = candidates[ci];
                    const int patternStep = (absoluteStep % stepCount + stepCount) % stepCount;
                    const float offset = microTiming[(size_t)source][(size_t)patternStep].load();
                    if (localPosition + 0.000001 < (double)absoluteStep + offset) continue;
                    if (lastTriggeredStep[(size_t)source].load() == absoluteStep) continue;
                    lastTriggeredStep[(size_t)source].store(absoluteStep);
                    const float event = events[(size_t)source][(size_t)patternStep].load();
                    const float probability = juce::jlimit(0.0f, 1.0f, event * (0.62f + density * 0.72f));
                    if (event > 0.01f && random.nextFloat() < probability)
                    {
                        const float human = (1.0f - chaos * 0.32f) + random.nextFloat() * chaos * 0.36f;
                        const float note = eventPitch[(size_t)source][(size_t)patternStep].load();
                        triggerSource(source, event * human, fragment, pitch, chaos, grain, note);
                    }
                }
            }
            // Autonomous development happens at bar boundaries. HOLD freezes the current state.
            const int absoluteQuarter = (int)std::floor(ppq + 0.00001);
            if (!evolutionHeld.load() && evolve > 0.001f && absoluteQuarter > 0 && absoluteQuarter % 8 == 0 && absoluteQuarter != lastEvolutionQuarter)
            {
                lastEvolutionQuarter = absoluteQuarter;
                if (random.nextFloat() < evolve * 0.85f) generateInternal(true, 0.08f + evolve * 0.24f);
            }
        }
        float left = 0.0f, right = 0.0f;
        for (auto& v : voices)
        {
            if (!v.active || v.source < 0) continue;
            const auto& src = samples[(size_t)v.source];
            const int i = (int)v.position;
            if (i < 0 || i >= src.getNumSamples() || (v.increment < 0.0 && i < v.end) || (v.increment > 0.0 && i >= v.end) || v.age >= v.grainLength) { v.active = false; continue; }
            const int ch = src.getNumChannels();
            const float l = src.getSample(0, i);
            const float r = ch > 1 ? src.getSample(1, i) : l;
            const float phase = (float)v.age / (float)juce::jmax(1, v.grainLength - 1);
            const float window = 0.5f - 0.5f * std::cos(juce::MathConstants<float>::twoPi * phase);
            left += l * v.gain * window; right += r * v.gain * window;
            v.position += v.increment; ++v.age;
        }
        left = std::tanh(left * 1.25f) * output;
        right = std::tanh(right * 1.25f) * output;
        if (buffer.getNumChannels() > 0) buffer.setSample(0, n, left);
        if (buffer.getNumChannels() > 1) buffer.setSample(1, n, right);
    }
}

void GodEAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    for (int s = 0; s < sourceCount; ++s)
    {
        state.setProperty("lock" + juce::String(s), isSourceLocked(s), nullptr);
        for (int k = 0; k < stepCount; ++k) { const auto key = juce::String(s) + "_" + juce::String(k); state.setProperty("e" + key, events[(size_t)s][(size_t)k].load(), nullptr); state.setProperty("p" + key, eventPitch[(size_t)s][(size_t)k].load(), nullptr); state.setProperty("m" + key, microTiming[(size_t)s][(size_t)k].load(), nullptr); }
    }
    state.setProperty("evolutionHeld", evolutionHeld.load(), nullptr);
    for (int s = 0; s < sourceCount; ++s) state.setProperty("rate" + juce::String(s), sourceRate[(size_t)s].load(), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary(*xml, dest);
}
void GodEAudioProcessor::setStateInformation(const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml && xml->hasTagName(parameters.state.getType()))
    {
        auto state = juce::ValueTree::fromXml(*xml); parameters.replaceState(state);
        for (int s = 0; s < sourceCount; ++s)
        {
            setSourceLocked(s, (bool)state.getProperty("lock" + juce::String(s), false));
            for (int k = 0; k < stepCount; ++k) { const auto key = juce::String(s) + "_" + juce::String(k); events[(size_t)s][(size_t)k].store((float)state.getProperty("e" + key, 0.0f)); eventPitch[(size_t)s][(size_t)k].store((float)state.getProperty("p" + key, 0.0f)); microTiming[(size_t)s][(size_t)k].store((float)state.getProperty("m" + key, 0.0f)); }
        }
        evolutionHeld.store((bool)state.getProperty("evolutionHeld", false));
        for (int s = 0; s < sourceCount; ++s) sourceRate[(size_t)s].store((float)state.getProperty("rate" + juce::String(s), 1.0f));
    }
}
juce::AudioProcessorEditor* GodEAudioProcessor::createEditor() { return new GodEAudioProcessorEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GodEAudioProcessor(); }
