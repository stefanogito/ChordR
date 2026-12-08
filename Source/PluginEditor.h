#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

namespace pop
{
    inline const juce::Colour bgTop    { 0xff241046 };
    inline const juce::Colour bgBottom { 0xff0b0718 };
    inline const juce::Colour panel    { 0xff2a1a52 };
    inline const juce::Colour pink     { 0xffff4fa3 };
    inline const juce::Colour cyan     { 0xff3ef2e0 };
    inline const juce::Colour yellow   { 0xffffd23f };
    inline const juce::Colour textDim  { 0xffb7a6e0 };

    inline juce::Colour slotColour (int slot)
    {
        static const juce::uint32 c[] = { 0xffff4fa3, 0xffffa14f, 0xffffd23f, 0xff7dff6b,
                                          0xff3ef2e0, 0xff4f9dff, 0xffa66bff, 0xffff6bd8 };
        return juce::Colour (c[((slot % 8) + 8) % 8]);
    }

    class LookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        LookAndFeel();
        void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                               float startAngle, float endAngle, juce::Slider&) override;
        void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                                   bool highlighted, bool down) override;
        void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
        void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
        juce::Label* createSliderTextBox (juce::Slider&) override;
    };
}

//==============================================================================
// A clickable, optionally draggable, optionally droppable tile.
// Used for the progression pads, the custom slots and the Chord Lab chips.
//==============================================================================
class Tile : public juce::Component, public juce::DragAndDropTarget
{
public:
    enum Style { PadStyle, ChipStyle, EmptySlotStyle };

    std::function<void()> onPress, onRelease, onRightClick;
    std::function<juce::var()> dragDescription;           // empty var = not draggable
    std::function<void (const juce::var&)> onDrop;

    juce::String title, subtitle;
    juce::Colour colour = pop::pink;
    Style style = PadStyle;
    bool lit = false, selected = false, acceptsDrops = false;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp   (const juce::MouseEvent&) override;

    bool isInterestedInDragSource (const SourceDetails&) override;
    void itemDragEnter (const SourceDetails&) override { dropHover = true;  repaint(); }
    void itemDragExit  (const SourceDetails&) override { dropHover = false; repaint(); }
    void itemDropped   (const SourceDetails&) override;

private:
    bool pressed = false, dragging = false, dropHover = false;
};

//==============================================================================
class ChordPopEditor : public juce::AudioProcessorEditor,
                       public juce::DragAndDropContainer,
                       public juce::DragAndDropTarget,
                       private juce::Timer
{
public:
    explicit ChordPopEditor (ChordPopProcessor&);
    ~ChordPopEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // Dropping a custom slot anywhere that isn't a slot removes it
    bool isInterestedInDragSource (const SourceDetails&) override;
    void itemDragEnter (const SourceDetails&) override { deleteHover = true; }
    void itemDragExit  (const SourceDetails&) override { deleteHover = false; }
    void itemDropped   (const SourceDetails&) override;

private:
    void timerCallback() override;
    void setChoice (const juce::String& id, int index);
    int  getChoice (const juce::String& id) const;
    bool isCustom() const;
    void refreshFromParameters();
    void layoutPads();
    void spawnParticles (uint64_t lo, uint64_t hi, juce::Colour c);
    juce::Rectangle<float> keyRect (int note, bool& isBlack) const;

    // custom progression editing
    void handleDropOnSlot (int slot, const juce::var& desc);
    void removeCustomSlot (int slot);
    void copyPresetToCustom();
    void preview (int offset, int type, int slot);
    void stopPreview();
    juce::String labChordName() const;

    ChordPopProcessor& proc;
    pop::LookAndFeel lnf;

    juce::TextButton modeButtons[3];
    juce::OwnedArray<juce::TextButton> typeButtons;
    juce::TextButton prevPreset { "<" }, nextPreset { ">" }, actionButton;
    juce::TextButton moodButton, spiceButton, keyLockButton, rollButton { "ROLL" };
    juce::String lastRecipe;
    std::mt19937 rollRng { (unsigned) juce::Time::currentTimeMillis() };
    void roll();
    void cycleChoice (const juce::String& id, int count);
    Tile pads[chords::maxSteps];

    // Chord Lab
    Tile labCard;
    Tile rootChips[12];
    juce::OwnedArray<Tile> labTypeChips;
    int labRoot = 9, labType = chords::Min9;   // absolute root pitch class

    juce::Slider keyKnob, octaveKnob, invKnob, spreadKnob, strumKnob, humanKnob, grooveKnob;
    juce::Label  keyLbl, octaveLbl, invLbl, spreadLbl, strumLbl, humanLbl, grooveLbl;
    juce::ToggleButton bassToggle { "Bass note" };

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::vector<std::unique_ptr<SA>> sliderAttachments;
    std::unique_ptr<BA> bassAttachment;

    juce::Rectangle<int> displayArea, rightPanel, labArea, keyboardArea;

    struct Particle { float x, y, vx, vy, life, size; juce::Colour c; };
    std::vector<Particle> particles;

    int lastCounter = 0;
    float pulse = 0.0f;
    float phase = 0.0f;
    uint64_t notesLo = 0, notesHi = 0;
    int lastMode = -1, lastPreset = -1, lastKey = -1, lastCustomVersion = -1;
    bool deleteHover = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordPopEditor)
};
