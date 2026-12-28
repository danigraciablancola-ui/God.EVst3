#include "PluginEditor.h"

namespace
{
const juce::Colour bg(0xff171917), panel(0xff222722), panel2(0xff292f29), cream(0xffeee9dc), muted(0xff92998e), amber(0xffe6a34a), sage(0xff9aab96), line(0xff3a413a);
const std::array<juce::String, 7> names { "DENSITY", "CHAOS", "GROOVE", "FRAGMENT", "PITCH", "EVOLVE", "GRAIN" };
const std::array<juce::String, 7> ids { "density", "chaos", "groove", "fragment", "pitch", "evolve", "grain" };
}

GodEAudioProcessorEditor::GodEAudioProcessorEditor(GodEAudioProcessor& p)
 : AudioProcessorEditor(&p), processor(p)
{
    setSize(900, 690);
    title.setText("God.E", juce::dontSendNotification); title.setFont(juce::Font(juce::FontOptions(38.0f, juce::Font::bold))); title.setColour(juce::Label::textColourId, cream); addAndMakeVisible(title);
    subtitle.setText("GENERATIVE MICRO SAMPLER     /     DON GODI", juce::dontSendNotification); subtitle.setFont(juce::Font(juce::FontOptions(10.5f))); subtitle.setColour(juce::Label::textColourId, muted); addAndMakeVisible(subtitle);
    sourceHeading.setText("01   SOUND SOURCES", juce::dontSendNotification); engineHeading.setText("02   GENERATIVE ENGINE", juce::dontSendNotification);
    for (auto* l : { &sourceHeading, &engineHeading }) { l->setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold))); l->setColour(juce::Label::textColourId, sage); addAndMakeVisible(*l); }
    footer.setText("LOAD ANY SOUND  /  GENERATE  /  MUTATE  /  LOCK WHAT YOU LOVE", juce::dontSendNotification); footer.setFont(juce::Font(juce::FontOptions(9.5f))); footer.setColour(juce::Label::textColourId, muted); addAndMakeVisible(footer);

    for (int i = 0; i < 7; ++i)
    {
        auto& slider = knobs[(size_t)i];
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 62, 18);
        slider.setColour(juce::Slider::rotarySliderFillColourId, i == 1 ? amber : sage);
        slider.setColour(juce::Slider::rotarySliderOutlineColourId, line);
        slider.setColour(juce::Slider::thumbColourId, cream);
        slider.setColour(juce::Slider::textBoxTextColourId, cream);
        slider.setColour(juce::Slider::textBoxBackgroundColourId, panel);
        addAndMakeVisible(slider);
        auto& label = knobLabels[(size_t)i]; label.setText(names[(size_t)i], juce::dontSendNotification);
        label.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold))); label.setColour(juce::Label::textColourId, muted); label.setJustificationType(juce::Justification::centred); addAndMakeVisible(label);
        attachments[(size_t)i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters, ids[(size_t)i], slider);
    }

    keyLabel.setText("KEY", juce::dontSendNotification); scaleLabel.setText("SCALE", juce::dontSendNotification);
    for (auto* l : { &keyLabel, &scaleLabel }) { l->setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::bold))); l->setColour(juce::Label::textColourId, muted); addAndMakeVisible(*l); }
    rootChoice.addItemList(juce::StringArray { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" }, 1);
    scaleChoice.addItemList(juce::StringArray { "Dorian", "Minor", "Major", "Mixolydian", "Lydian", "Minor Pent." }, 1);
    rootChoice.setColour(juce::ComboBox::backgroundColourId, panel2); rootChoice.setColour(juce::ComboBox::textColourId, cream);
    scaleChoice.setColour(juce::ComboBox::backgroundColourId, panel2); scaleChoice.setColour(juce::ComboBox::textColourId, cream);
    addAndMakeVisible(rootChoice); addAndMakeVisible(scaleChoice);
    rootAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters, "root", rootChoice);
    scaleAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters, "scale", scaleChoice);

    for (int i = 0; i < GodEAudioProcessor::sourceCount; ++i)
    {
        auto& b = sourceButtons[(size_t)i]; b.setButtonText(juce::String(i + 1).paddedLeft('0', 2) + "   " + processor.getSampleName(i));
        b.setJustificationType(juce::Justification::centredLeft); b.setColour(juce::TextButton::buttonColourId, panel2); b.setColour(juce::TextButton::textColourOffId, cream); b.setColour(juce::TextButton::buttonOnColourId, panel2); addAndMakeVisible(b);
        b.onClick = [this, i] { chooser.launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, i](const juce::FileChooser& fc) { auto f = fc.getResult(); if (f.existsAsFile() && processor.loadSample(i, f)) sourceButtons[(size_t)i].setButtonText(juce::String(i + 1).paddedLeft('0', 2) + "   " + processor.getSampleName(i)); }); };
        auto& lock = lockButtons[(size_t)i]; lock.setButtonText("LOCK"); lock.setToggleState(false, juce::dontSendNotification); lock.setColour(juce::ToggleButton::textColourId, muted); lock.onClick = [this, i] { processor.setSourceLocked(i, lockButtons[(size_t)i].getToggleState()); }; addAndMakeVisible(lock);
    }
    generateButton.setColour(juce::TextButton::buttonColourId, amber); generateButton.setColour(juce::TextButton::textColourOffId, bg); generateButton.setColour(juce::TextButton::textColourOnId, bg); generateButton.onClick = [this] { processor.generate(); }; addAndMakeVisible(generateButton);
    mutateButton.setColour(juce::TextButton::buttonColourId, panel2); mutateButton.setColour(juce::TextButton::textColourOffId, cream); mutateButton.onClick = [this] { processor.mutate(); }; addAndMakeVisible(mutateButton);
    holdButton.setColour(juce::TextButton::buttonColourId, panel2); holdButton.setColour(juce::TextButton::textColourOffId, cream); holdButton.setClickingTogglesState(true); holdButton.onClick = [this] { processor.setEvolutionHeld(holdButton.getToggleState()); holdButton.setButtonText(holdButton.getToggleState() ? "EVOLUTION HELD" : "HOLD EVOLUTION"); }; addAndMakeVisible(holdButton);
}

void GodEAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(bg);
    g.setColour(amber); g.fillRect(25.0f, 25.0f, 4.0f, 54.0f);
    g.setColour(line); g.drawLine(25.0f, 94.0f, 875.0f, 94.0f, 1.0f);
    g.setColour(panel); g.fillRoundedRectangle(25.0f, 125.0f, 850.0f, 212.0f, 10.0f);
    g.setColour(panel); g.fillRoundedRectangle(25.0f, 365.0f, 850.0f, 285.0f, 10.0f);
    g.setColour(line); g.drawLine(45.0f, 402.0f, 855.0f, 402.0f, 1.0f);
    g.setColour(amber); g.setFont(10.0f); g.drawText("01", 845, 105, 25, 16, juce::Justification::centredRight);
    g.setColour(muted); g.setFont(9.5f); g.drawText("SAMPLE POOL  /  8 FLEXIBLE SOURCES  /  MICROTIMING + GRAIN ENGINE", 45, 616, 590, 18, juce::Justification::left);
}
void GodEAudioProcessorEditor::resized()
{
    title.setBounds(43, 19, 170, 52); subtitle.setBounds(215, 39, 390, 22);
    generateButton.setBounds(565, 29, 100, 38); mutateButton.setBounds(673, 29, 92, 38); holdButton.setBounds(773, 29, 102, 38);
    sourceHeading.setBounds(45, 139, 260, 22); engineHeading.setBounds(45, 379, 300, 22);
    const int sourceW = 390, sourceH = 68;
    for (int i = 0; i < GodEAudioProcessor::sourceCount; ++i)
    {
        const int col = i % 4, row = i / 4;
        const int x = 45 + col * 205, y = 172 + row * 72;
        sourceButtons[(size_t)i].setBounds(x, y, 145, sourceH - 12);
        lockButtons[(size_t)i].setBounds(x + 148, y + 9, 48, 32);
    }
    for (int i = 0; i < 7; ++i)
    {
        const int x = 39 + i * 119;
        knobLabels[(size_t)i].setBounds(x, 414, 108, 20);
        knobs[(size_t)i].setBounds(x + 3, 433, 102, 154);
    }
    keyLabel.setBounds(650, 606, 35, 18); rootChoice.setBounds(687, 603, 65, 24);
    scaleLabel.setBounds(760, 606, 45, 18); scaleChoice.setBounds(806, 603, 68, 24);
    footer.setBounds(45, 652, 600, 18);
}
