#include "PluginEditor.h"

using namespace juce;

//==============================================================================
//  Look & feel
//==============================================================================
pop::LookAndFeel::LookAndFeel()
{
    setColour (Slider::textBoxTextColourId, Colours::white);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Label::textColourId, pop::textDim);
    setColour (TextButton::textColourOffId, pop::textDim);
    setColour (TextButton::textColourOnId, Colours::white);
}

void pop::LookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                         float startAngle, float endAngle, Slider& s)
{
    auto bounds = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.0f);
    const float size   = jmin (bounds.getWidth(), bounds.getHeight());
    bounds = bounds.withSizeKeepingCentre (size, size);
    const auto centre  = bounds.getCentre();
    const float radius = size * 0.5f;
    const float angle  = startAngle + pos * (endAngle - startAngle);
    const auto accent  = s.findColour (Slider::rotarySliderFillColourId);

    // knob body
    ColourGradient body (Colour (0xff3b2870), centre.x, bounds.getY(),
                         Colour (0xff160c2e), centre.x, bounds.getBottom(), false);
    g.setGradientFill (body);
    g.fillEllipse (bounds.reduced (radius * 0.22f));

    // track
    Path track;
    track.addCentredArc (centre.x, centre.y, radius - 3, radius - 3, 0, startAngle, endAngle, true);
    g.setColour (Colours::white.withAlpha (0.08f));
    g.strokePath (track, PathStrokeType (5.0f, PathStrokeType::curved, PathStrokeType::rounded));

    // value arc with glow
    Path arc;
    arc.addCentredArc (centre.x, centre.y, radius - 3, radius - 3, 0, startAngle, angle, true);
    g.setColour (accent.withAlpha (0.25f));
    g.strokePath (arc, PathStrokeType (10.0f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (accent);
    g.strokePath (arc, PathStrokeType (5.0f, PathStrokeType::curved, PathStrokeType::rounded));

    // pointer dot
    const float dotR = radius * 0.52f;
    const Point<float> dot (centre.x + dotR * std::sin (angle), centre.y - dotR * std::cos (angle));
    g.setColour (Colours::white);
    g.fillEllipse (Rectangle<float> (7.0f, 7.0f).withCentre (dot));
}

void pop::LookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&,
                                             bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (2.0f);
    const auto accent = b.findColour (TextButton::buttonOnColourId);
    const bool on = b.getToggleState();

    if (on)
    {
        g.setColour (accent.withAlpha (0.3f));
        g.fillRoundedRectangle (r.expanded (2.0f), 10.0f);
        ColourGradient grad (accent.brighter (0.2f), r.getX(), r.getY(),
                             accent.darker (0.3f), r.getX(), r.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (r, 8.0f);
    }
    else
    {
        g.setColour (pop::panel.brighter (highlighted ? 0.25f : 0.0f).darker (down ? 0.2f : 0.0f));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (Colours::white.withAlpha (0.08f));
        g.drawRoundedRectangle (r, 8.0f, 1.0f);
    }
}

void pop::LookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    g.setColour (b.getToggleState() ? Colour (0xff12081f) : pop::textDim.brighter (0.2f));
    g.setFont (FontOptions (jmin (15.0f, (float) b.getHeight() * 0.48f), Font::bold));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (4, 2), Justification::centred, 1);
}

void pop::LookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat();
    auto pill = r.withSizeKeepingCentre (54.0f, 28.0f).withY (r.getY() + 22.0f);
    g.setColour (pop::textDim);
    g.setFont (FontOptions (12.0f, Font::bold));
    g.drawText (b.getButtonText().toUpperCase(), r.withHeight (16.0f), Justification::centred);
    const bool on = b.getToggleState();

    g.setColour (on ? pop::yellow.withAlpha (0.9f) : pop::panel.brighter (highlighted ? 0.2f : 0.0f));
    g.fillRoundedRectangle (pill, 14.0f);
    auto knob = Rectangle<float> (22.0f, 22.0f).withCentre ({ on ? pill.getRight() - 14.0f : pill.getX() + 14.0f,
                                                              pill.getCentreY() });
    g.setColour (on ? Colour (0xff12081f) : pop::textDim);
    g.fillEllipse (knob);

    g.setColour (Colours::white);
    g.setFont (FontOptions (14.0f, Font::bold));
    g.drawText (on ? "ON" : "OFF", r.withTop (pill.getBottom() + 4).withHeight (20), Justification::centred);
}

Label* pop::LookAndFeel::createSliderTextBox (Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (FontOptions (14.0f, Font::bold));
    l->setJustificationType (Justification::centred);
    return l;
}

//==============================================================================
//  Tile
//==============================================================================
void Tile::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (3.0f);
    const bool active = lit || pressed || selected;

    if (style == EmptySlotStyle)
    {
        Path outline;
        outline.addRoundedRectangle (r, 12.0f);
        Path dashed;
        const float dashes[] = { 6.0f, 5.0f };
        PathStrokeType (2.0f).createDashedStroke (dashed, outline, dashes, 2);
        g.setColour (dropHover ? pop::cyan : pop::textDim.withAlpha (0.5f));
        if (dropHover)
        {
            g.setColour (pop::cyan.withAlpha (0.15f));
            g.fillRoundedRectangle (r, 12.0f);
            g.setColour (pop::cyan);
        }
        g.fillPath (dashed);
        g.setFont (FontOptions (26.0f, Font::bold));
        g.drawText ("+", r.withTrimmedBottom (r.getHeight() * 0.3f), Justification::centred);
        g.setFont (FontOptions (11.0f));
        g.drawText (subtitle, r.withTrimmedTop (r.getHeight() * 0.6f), Justification::centred);
        return;
    }

    const float corner = style == ChipStyle ? 8.0f : 12.0f;

    if (active || dropHover)
    {
        g.setColour ((dropHover ? pop::cyan : colour).withAlpha (0.35f));
        g.fillRoundedRectangle (r.expanded (3.0f), corner + 2.0f);
    }

    if (style == ChipStyle && ! active)
    {
        g.setColour (pop::panel);
        g.fillRoundedRectangle (r, corner);
        g.setColour (colour.withAlpha (0.45f));
        g.drawRoundedRectangle (r, corner, 1.2f);
    }
    else
    {
        ColourGradient grad (active ? colour.brighter (0.3f) : colour.withAlpha (0.28f), r.getX(), r.getY(),
                             active ? colour.darker (0.2f)   : colour.withAlpha (0.10f), r.getX(), r.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (r, corner);
        g.setColour (dropHover ? pop::cyan : colour.withAlpha (active ? 1.0f : 0.6f));
        g.drawRoundedRectangle (r, corner, dropHover ? 3.0f : 2.0f);
    }

    const auto ink = active ? Colour (0xff12081f) : Colours::white;

    if (style == ChipStyle)
    {
        g.setColour (ink);
        g.setFont (FontOptions (jmin (14.0f, r.getHeight() * 0.5f), Font::bold));
        g.drawFittedText (title, r.reduced (3).toNearestInt(), Justification::centred, 1);
        return;
    }

    g.setColour (ink);
    g.setFont (FontOptions (jmin (24.0f, r.getWidth() * 0.26f), Font::bold));
    g.drawFittedText (title, r.reduced (4).toNearestInt().withTrimmedBottom ((int) (r.getHeight() * 0.3f)),
                      Justification::centred, 1);

    g.setColour (active ? ink.withAlpha (0.7f) : pop::textDim);
    g.setFont (FontOptions (12.0f));
    g.drawText (subtitle, r.withTrimmedTop (r.getHeight() * 0.62f), Justification::centred);
}

void Tile::mouseDown (const MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        if (onRightClick) onRightClick();
        return;
    }
    pressed = true;
    dragging = false;
    if (onPress) onPress();
    repaint();
}

void Tile::mouseDrag (const MouseEvent& e)
{
    if (dragging || ! pressed || e.getDistanceFromDragStart() < 6 || ! dragDescription)
        return;

    const auto desc = dragDescription();
    if (desc.isVoid())
        return;

    dragging = true;
    pressed = false;
    if (onRelease) onRelease();   // stop the audition while dragging
    repaint();

    if (auto* container = DragAndDropContainer::findParentDragContainerFor (this))
    {
        auto img = createComponentSnapshot (getLocalBounds(), true, 1.0f);
        img.multiplyAllAlphas (0.85f);
        container->startDragging (desc, this, ScaledImage (img));
    }
}

void Tile::mouseUp (const MouseEvent&)
{
    if (pressed && onRelease) onRelease();
    pressed = false;
    dragging = false;
    repaint();
}

bool Tile::isInterestedInDragSource (const SourceDetails& d)
{
    if (! acceptsDrops) return false;   // dropping a slot back onto itself is a harmless no-op
    const auto s = d.description.toString();
    return s.startsWith ("chord:") || s.startsWith ("slot:");
}

void Tile::itemDropped (const SourceDetails& d)
{
    dropHover = false;
    repaint();
    if (onDrop) onDrop (d.description);
}

//==============================================================================
//  Editor
//==============================================================================
namespace
{
    String dragChord (int offset, int type)  { return "chord:" + String (offset) + ":" + String (type); }
    const char* whiteNames[] = { "C", "D", "E", "F", "G", "A", "B" };
}

ChordPopEditor::ChordPopEditor (ChordPopProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    const char* modeNames[] = { "Chord", "Keys", "Step" };
    const char* modeTips[]  = { "Every note becomes the chord type you pick",
                                "White keys C, D, E... play the progression's chords",
                                "Any key steps to the next chord of the progression" };
    for (int i = 0; i < 3; ++i)
    {
        auto& b = modeButtons[i];
        b.setButtonText (modeNames[i]);
        b.setTooltip (modeTips[i]);
        b.setColour (TextButton::buttonOnColourId, pop::cyan);
        b.onClick = [this, i] { setChoice ("mode", i); };
        addAndMakeVisible (b);
    }

    const auto& types = chords::chordTypes();
    for (int i = 0; i < (int) types.size(); ++i)
    {
        auto* b = typeButtons.add (new TextButton (types[(size_t) i].name));
        b->setColour (TextButton::buttonOnColourId, pop::slotColour (i % 8));
        b->onClick = [this, i] { setChoice ("chordType", i); };
        addChildComponent (b);
    }

    const int numPresets = ChordEngine::customPresetIndex() + 1;   // factory presets + Custom
    prevPreset.onClick = [this, numPresets] { setChoice ("preset", (getChoice ("preset") + numPresets - 1) % numPresets); };
    nextPreset.onClick = [this, numPresets] { setChoice ("preset", (getChoice ("preset") + 1) % numPresets); };
    addChildComponent (prevPreset);
    addChildComponent (nextPreset);

    actionButton.setColour (TextButton::buttonOnColourId, pop::yellow);
    actionButton.onClick = [this]
    {
        if (isCustom()) proc.setCustom ({});
        else            copyPresetToCustom();
    };
    addChildComponent (actionButton);

    // Progression generator controls
    moodButton.setTooltip ("Mood of the next roll: Moody / Deep use minor keys, Uplifting uses major keys");
    moodButton.onClick = [this] { cycleChoice ("genMood", 4); };
    spiceButton.setTooltip ("Plain = triads, Warm = 7ths & add9, Lush = 9ths & 11ths");
    spiceButton.onClick = [this] { cycleChoice ("genSpice", 3); };
    keyLockButton.setTooltip ("Free: each roll picks a key that suits the mood. Locked: keep your current key");
    keyLockButton.setColour (TextButton::buttonOnColourId, pop::textDim);
    keyLockButton.onClick = [this] { cycleChoice ("genKeyLock", 2); };
    rollButton.setTooltip ("Generate a new progression into the Custom slot");
    rollButton.setColour (TextButton::buttonOnColourId, pop::pink);
    rollButton.setToggleState (true, dontSendNotification);
    rollButton.onClick = [this] { roll(); };
    for (auto* b : { &moodButton, &spiceButton, &keyLockButton, &rollButton })
        addChildComponent (*b);

    // --- progression pads / custom slots ---
    for (int i = 0; i < chords::maxSteps; ++i)
    {
        auto& t = pads[i];
        t.colour = pop::slotColour (i);
        t.onPress = [this, i]
        {
            const auto v = ChordEngine::view (proc.currentSettings());
            if (i < v.count) preview (v.steps[i].offset, v.steps[i].type, i);
        };
        t.onRelease = [this] { stopPreview(); };
        t.dragDescription = [this, i]() -> var
        {
            const auto v = ChordEngine::view (proc.currentSettings());
            if (i >= v.count) return {};
            if (isCustom()) return "slot:" + String (i);                   // move / remove
            return dragChord (v.steps[i].offset, v.steps[i].type);         // copy into custom
        };
        t.onDrop = [this, i] (const var& d) { handleDropOnSlot (i, d); };
        t.onRightClick = [this, i] { if (isCustom()) removeCustomSlot (i); };
        addChildComponent (t);
    }

    // --- Chord Lab ---
    labCard.colour = pop::pink;
    labCard.subtitle = "drag me!";
    labCard.onPress   = [this] { preview (labRoot - getChoice ("key"), labType, -1); };
    labCard.onRelease = [this] { stopPreview(); };
    labCard.dragDescription = [this]() -> var { return dragChord ((labRoot - getChoice ("key") + 12) % 12, labType); };
    addAndMakeVisible (labCard);

    for (int i = 0; i < 12; ++i)
    {
        auto& c = rootChips[i];
        c.style = Tile::ChipStyle;
        c.title = chords::noteName (i);
        c.colour = pop::cyan;
        c.onPress = [this, i]
        {
            labRoot = i;
            preview (labRoot - getChoice ("key"), labType, -1);
            refreshFromParameters();
        };
        c.onRelease = [this] { stopPreview(); };
        c.dragDescription = [this, i]() -> var { return dragChord ((i - getChoice ("key") + 12) % 12, labType); };
        addAndMakeVisible (c);
    }

    for (int i = 0; i < (int) types.size(); ++i)
    {
        auto* c = labTypeChips.add (new Tile());
        c->style = Tile::ChipStyle;
        c->colour = pop::slotColour (i % 8);
        c->title = String (chords::noteName (labRoot)) + types[(size_t) i].suffix;
        c->onPress = [this, i]
        {
            labType = i;
            preview (labRoot - getChoice ("key"), labType, -1);
            refreshFromParameters();
        };
        c->onRelease = [this] { stopPreview(); };
        c->dragDescription = [this, i]() -> var { return dragChord ((labRoot - getChoice ("key") + 12) % 12, i); };
        addAndMakeVisible (c);
    }

    // --- knobs ---
    struct KnobDef { Slider* s; Label* l; const char* id; const char* name; Colour c; };
    KnobDef knobs[] = {
        { &keyKnob,    &keyLbl,    "key",       "KEY",       pop::pink },
        { &octaveKnob, &octaveLbl, "octave",    "OCTAVE",    pop::yellow },
        { &invKnob,    &invLbl,    "inversion", "VOICING",   pop::cyan },
        { &spreadKnob, &spreadLbl, "spread",    "SPREAD",    Colour (0xffa66bff) },
        { &strumKnob,  &strumLbl,  "strum",     "STRUM",     Colour (0xff7dff6b) },
        { &humanKnob,  &humanLbl,  "humanize",  "HUMANIZE",  Colour (0xffffa14f) },
        { &grooveKnob, &grooveLbl, "groove",    "GROOVE",    pop::pink },
    };
    for (auto& k : knobs)
    {
        k.s->setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
        k.s->setColour (Slider::rotarySliderFillColourId, k.c);
        k.s->setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
        k.s->setColour (Slider::textBoxBackgroundColourId, Colours::black.withAlpha (0.25f));
        k.s->setColour (Slider::textBoxTextColourId, Colours::white);
        k.s->setTextBoxStyle (Slider::TextBoxBelow, true, 80, 20);
        addAndMakeVisible (*k.s);
        sliderAttachments.push_back (std::make_unique<SA> (proc.apvts, k.id, *k.s));

        k.l->setText (k.name, dontSendNotification);
        k.l->setJustificationType (Justification::centred);
        k.l->setFont (FontOptions (12.0f, Font::bold));
        addAndMakeVisible (*k.l);
    }
    humanKnob.textFromValueFunction = [] (double v) { return String (roundToInt (v * 100)) + " %"; };
    humanKnob.updateText();
    strumKnob.textFromValueFunction = [] (double v) { return v < 0.5 ? String ("off") : String (roundToInt (v)) + " ms"; };
    strumKnob.updateText();

    addAndMakeVisible (bassToggle);
    bassAttachment = std::make_unique<BA> (proc.apvts, "bass", bassToggle);

    labRoot = getChoice ("key");
    setSize (780, 660);
    refreshFromParameters();
    startTimerHz (60);
}

ChordPopEditor::~ChordPopEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void ChordPopEditor::setChoice (const String& id, int index)
{
    if (auto* p = proc.apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 ((float) index));
        p->endChangeGesture();
    }
    refreshFromParameters();
}

int  ChordPopEditor::getChoice (const String& id) const { return (int) proc.apvts.getRawParameterValue (id)->load(); }
bool ChordPopEditor::isCustom() const { return getChoice ("preset") >= ChordEngine::customPresetIndex(); }

void ChordPopEditor::preview (int offset, int type, int slot)
{
    proc.previewRequest.store (ChordEngine::encodePreview (offset, type, slot));
}

void ChordPopEditor::stopPreview() { proc.previewOffRequest.store (true); }

void ChordPopEditor::cycleChoice (const String& id, int count)
{
    setChoice (id, (getChoice (id) + 1) % count);
}

void ChordPopEditor::roll()
{
    const auto g = chords::generateProgression (getChoice ("genMood"), getChoice ("genSpice"), rollRng);
    proc.setCustom (g.steps);
    if (getChoice ("genKeyLock") == 0)
        setChoice ("key", g.suggestedKey);
    setChoice ("preset", ChordEngine::customPresetIndex());
    lastRecipe = String (g.recipe) + "   in " + chords::noteName (getChoice ("key")) + (g.minor ? " minor" : " major");
    pulse = 1.0f;
    repaint();
}

String ChordPopEditor::labChordName() const { return chords::chordName (labRoot, labType); }

//==============================================================================
// Custom progression editing
//==============================================================================
void ChordPopEditor::handleDropOnSlot (int slot, const var& desc)
{
    auto steps = proc.getCustom();
    const auto s = desc.toString();
    const bool onFilled = slot < (int) steps.size();

    if (s.startsWith ("chord:"))
    {
        const auto parts = StringArray::fromTokens (s, ":", "");
        const chords::Step st { parts[1].getIntValue(), parts[2].getIntValue() };
        if (onFilled)                                   steps[(size_t) slot] = st;   // replace
        else if ((int) steps.size() < chords::maxSteps) steps.push_back (st);        // append
    }
    else if (s.startsWith ("slot:"))
    {
        const int from = s.fromFirstOccurrenceOf (":", false, false).getIntValue();
        if (! isPositiveAndBelow (from, (int) steps.size())) return;
        if (onFilled)
            std::swap (steps[(size_t) from], steps[(size_t) slot]);                 // swap
        else
        {
            const auto moved = steps[(size_t) from];                                // move to end
            steps.erase (steps.begin() + from);
            steps.push_back (moved);
        }
    }
    proc.setCustom (steps);
}

void ChordPopEditor::removeCustomSlot (int slot)
{
    auto steps = proc.getCustom();
    if (! isPositiveAndBelow (slot, (int) steps.size())) return;
    steps.erase (steps.begin() + slot);
    proc.setCustom (steps);
}

void ChordPopEditor::copyPresetToCustom()
{
    const auto v = ChordEngine::view (proc.currentSettings());
    proc.setCustom (std::vector<chords::Step> (v.steps, v.steps + v.count));
    setChoice ("preset", ChordEngine::customPresetIndex());
}

bool ChordPopEditor::isInterestedInDragSource (const SourceDetails& d)
{
    return d.description.toString().startsWith ("slot:");
}

void ChordPopEditor::itemDropped (const SourceDetails& d)
{
    deleteHover = false;
    removeCustomSlot (d.description.toString().fromFirstOccurrenceOf (":", false, false).getIntValue());
}

//==============================================================================
void ChordPopEditor::refreshFromParameters()
{
    const int mode   = getChoice ("mode");
    const int type   = getChoice ("chordType");
    const int preset = getChoice ("preset");
    const int key    = getChoice ("key");
    const int cv     = proc.customVersion.load();
    const bool custom = isCustom();

    for (int i = 0; i < 3; ++i)
        modeButtons[i].setToggleState (i == mode, dontSendNotification);

    for (int i = 0; i < typeButtons.size(); ++i)
    {
        typeButtons[i]->setVisible (mode == ChordEngine::ChordMode);
        typeButtons[i]->setToggleState (i == type, dontSendNotification);
    }

    const bool prog = mode != ChordEngine::ChordMode;
    prevPreset.setVisible (prog);
    nextPreset.setVisible (prog);
    actionButton.setVisible (prog);
    actionButton.setButtonText (custom ? "Clear" : "Copy to Custom");
    rollButton.setVisible (prog);
    for (auto* b : { &moodButton, &spiceButton, &keyLockButton })
        b->setVisible (prog && custom);
    static const char* moods[]  = { "Moody", "Uplifting", "Deep", "Surprise" };
    static const char* spices[] = { "Plain", "Warm", "Lush" };
    moodButton.setButtonText (moods[jlimit (0, 3, getChoice ("genMood"))]);
    spiceButton.setButtonText (spices[jlimit (0, 2, getChoice ("genSpice"))]);
    keyLockButton.setButtonText (getChoice ("genKeyLock") ? "Key: lock" : "Key: free");

    const auto settings = proc.currentSettings();
    const auto v = ChordEngine::view (settings);
    const bool minorReading = chords::readsAsMinor (v.steps, v.count);
    for (int i = 0; i < chords::maxSteps; ++i)
    {
        auto& t = pads[i];
        const bool filled = i < v.count;
        const bool plusSlot = custom && i == v.count;
        t.setVisible (prog && (filled || plusSlot));
        t.acceptsDrops = custom;
        t.style = plusSlot ? Tile::EmptySlotStyle : Tile::PadStyle;

        const String keyName = String (whiteNames[i % 7]) + (i >= 7 ? "'" : "");
        const String keyHint = mode == ChordEngine::KeysMode ? "key " + keyName : String ("step ") + String (i + 1);
        const String shortHint = mode == ChordEngine::KeysMode ? keyName : String (i + 1);
        t.title    = filled ? String (ChordEngine::slotName (settings, i)) : String();
        t.subtitle = plusSlot ? String (v.count == 0 ? "drop a chord here" : "drop to add")
                   : filled   ? String (chords::romanNumeral (v.steps[i].offset, v.steps[i].type, minorReading)) + "   " + shortHint
                              : keyHint;
        t.repaint();
    }

    // Chord Lab
    labCard.title = labChordName();
    labCard.colour = pop::slotColour (labType);
    labCard.repaint();
    for (int i = 0; i < 12; ++i)
    {
        rootChips[i].selected = (i == labRoot);
        rootChips[i].repaint();
    }
    for (int i = 0; i < labTypeChips.size(); ++i)
    {
        labTypeChips[i]->selected = (i == labType);
        labTypeChips[i]->title = String (chords::noteName (labRoot)) + chords::chordTypes()[(size_t) i].suffix;
        labTypeChips[i]->repaint();
    }

    if (mode != lastMode || preset != lastPreset || key != lastKey || cv != lastCustomVersion)
    {
        lastMode = mode; lastPreset = preset; lastKey = key; lastCustomVersion = cv;
        resized();
        repaint();
    }
}

void ChordPopEditor::layoutPads()
{
    auto r = rightPanel;
    r.removeFromTop (74);
    const auto v = ChordEngine::view (proc.currentSettings());
    const int shown = jmin (chords::maxSteps, v.count + (isCustom() ? 1 : 0));
    const int padW = r.getWidth() / jmax (4, shown);
    for (int i = 0; i < chords::maxSteps; ++i)
        pads[i].setBounds (r.getX() + i * padW, r.getY(), padW, r.getHeight());
}

void ChordPopEditor::resized()
{
    auto area = getLocalBounds().reduced (20);

    auto top = area.removeFromTop (44);
    auto modes = top.removeFromRight (300);
    for (auto& b : modeButtons)
        b.setBounds (modes.removeFromLeft (100).reduced (3));

    area.removeFromTop (12);
    auto hero = area.removeFromTop (170);
    displayArea = hero.removeFromLeft (250);
    hero.removeFromLeft (16);
    rightPanel = hero;

    {
        auto grid = rightPanel;
        const int cols = 6, rows = 3;
        const int cw = grid.getWidth() / cols, ch = grid.getHeight() / rows;
        for (int i = 0; i < typeButtons.size(); ++i)
            typeButtons[i]->setBounds (grid.getX() + (i % cols) * cw, grid.getY() + (i / cols) * ch, cw, ch);
    }
    {
        auto bar = rightPanel.withHeight (44);
        prevPreset.setBounds (bar.removeFromLeft (44).reduced (3));
        nextPreset.setBounds (bar.removeFromRight (44).reduced (3));
        auto row = Rectangle<int> (rightPanel.getX(), rightPanel.getY() + 45, rightPanel.getWidth(), 28);
        rollButton.setBounds (row.removeFromRight (78));
        row.removeFromRight (4);
        if (isCustom())
        {
            actionButton.setBounds (row.removeFromRight (62));
            row.removeFromRight (10);
            moodButton.setBounds (row.removeFromLeft (100));
            spiceButton.setBounds (row.removeFromLeft (80));
            keyLockButton.setBounds (row.removeFromLeft (96));
        }
        else
            actionButton.setBounds (row.removeFromRight (124));
    }
    layoutPads();

    area.removeFromTop (14);
    auto knobRow = area.removeFromTop (116);
    Slider* knobs[] = { &keyKnob, &octaveKnob, &invKnob, &spreadKnob, &strumKnob, &humanKnob, &grooveKnob };
    Label*  labels[] = { &keyLbl, &octaveLbl, &invLbl, &spreadLbl, &strumLbl, &humanLbl, &grooveLbl };
    const int kw = knobRow.getWidth() / 8;
    for (int i = 0; i < 7; ++i)
    {
        auto cell = knobRow.removeFromLeft (kw);
        labels[i]->setBounds (cell.removeFromTop (18));
        knobs[i]->setBounds (cell);
    }
    bassToggle.setBounds (knobRow.withSizeKeepingCentre (80, 84));

    // Chord Lab
    area.removeFromTop (12);
    labArea = area.removeFromTop (138);
    {
        auto r = labArea.reduced (10, 8);
        r.removeFromTop (20);   // header text
        labCard.setBounds (r.removeFromLeft (140));
        r.removeFromLeft (12);
        auto roots = r.removeFromLeft (168);
        const int rw = roots.getWidth() / 4, rh = roots.getHeight() / 3;
        for (int i = 0; i < 12; ++i)
            rootChips[i].setBounds (roots.getX() + (i % 4) * rw, roots.getY() + (i / 4) * rh, rw, rh);
        r.removeFromLeft (12);
        const int tw = r.getWidth() / 6, th = r.getHeight() / 3;
        for (int i = 0; i < labTypeChips.size(); ++i)
            labTypeChips[i]->setBounds (r.getX() + (i % 6) * tw, r.getY() + (i / 6) * th, tw, th);
    }

    area.removeFromTop (12);
    keyboardArea = area;
}

Rectangle<float> ChordPopEditor::keyRect (int note, bool& isBlack) const
{
    static const int whiteIdx[12] = { 0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6 };
    constexpr int lowNote = 36, numWhite = 36; // C2 .. C7
    const float ww = (float) keyboardArea.getWidth() / (float) numWhite;
    const float kh = (float) keyboardArea.getHeight();

    const int pc = note % 12;
    isBlack = whiteIdx[pc] < 0;
    const int whiteBefore = ((note / 12) - (lowNote / 12)) * 7 + (isBlack ? whiteIdx[pc - 1] : whiteIdx[pc]);
    const float x = (float) keyboardArea.getX() + (float) whiteBefore * ww;

    if (! isBlack)
        return { x, (float) keyboardArea.getY(), ww, kh };

    return { x + ww * 0.68f, (float) keyboardArea.getY(), ww * 0.64f, kh * 0.6f };
}

void ChordPopEditor::spawnParticles (uint64_t lo, uint64_t hi, Colour c)
{
    Random& rnd = Random::getSystemRandom();
    for (int n = 36; n <= 96; ++n)
    {
        const bool on = n < 64 ? ((lo >> n) & 1) : ((hi >> (n - 64)) & 1);
        if (! on) continue;
        bool black = false;
        auto r = keyRect (n, black);
        for (int k = 0; k < 4; ++k)
            particles.push_back ({ r.getCentreX() + rnd.nextFloat() * 6 - 3, r.getY() - 2,
                                   rnd.nextFloat() * 1.6f - 0.8f, -(1.5f + rnd.nextFloat() * 2.5f),
                                   1.0f, 3.0f + rnd.nextFloat() * 5.0f, c });
    }
    if (particles.size() > 400)
        particles.erase (particles.begin(), particles.begin() + (long) (particles.size() - 400));
}

void ChordPopEditor::timerCallback()
{
    refreshFromParameters();

    phase += 0.01f;
    pulse *= 0.9f;

    notesLo = proc.engine.uiNotesLo.load();
    notesHi = proc.engine.uiNotesHi.load();
    const int slot = proc.engine.uiSlot.load();

    for (int i = 0; i < chords::maxSteps; ++i)
        pads[i].lit = (i == slot) && ((notesLo | notesHi) != 0 || proc.engine.uiHeld.load());

    const int counter = proc.engine.uiChordCounter.load();
    if (counter != lastCounter)
    {
        lastCounter = counter;
        pulse = 1.0f;
        spawnParticles (notesLo, notesHi, slot >= 0 ? pop::slotColour (slot)
                                                    : pop::slotColour (proc.engine.uiChordType.load()));
    }

    for (auto& p : particles)
    {
        p.x += p.vx; p.y += p.vy;
        p.vy *= 0.985f;
        p.life -= 0.012f;
    }
    particles.erase (std::remove_if (particles.begin(), particles.end(),
                                     [] (const Particle& p) { return p.life <= 0.0f; }), particles.end());
    repaint();
}

void ChordPopEditor::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();

    // background + drifting colour blobs
    g.setGradientFill (ColourGradient (pop::bgTop, 0, 0, pop::bgBottom, 0, b.getHeight(), false));
    g.fillAll();
    for (int i = 0; i < 3; ++i)
    {
        const float t = phase * (0.6f + 0.25f * (float) i) + (float) i * 2.1f;
        const float cx = b.getWidth()  * (0.5f + 0.38f * std::sin (t));
        const float cy = b.getHeight() * (0.45f + 0.3f * std::cos (t * 1.3f));
        const auto col = pop::slotColour (i * 3).withAlpha (0.10f);
        g.setGradientFill (ColourGradient (col, cx, cy, col.withAlpha (0.0f), cx + 220.0f, cy, true));
        g.fillEllipse (cx - 220, cy - 220, 440, 440);
    }

    // title
    {
        auto titleArea = Rectangle<float> (20, 18, 300, 44);
        g.setFont (FontOptions (34.0f, Font::bold));
        ColourGradient tg (pop::pink, titleArea.getX(), 0, pop::yellow, titleArea.getX() + 170, 0, false);
        g.setGradientFill (tg);
        g.drawText ("ChordPop", titleArea, Justification::centredLeft);
        g.setColour (pop::textDim);
        g.setFont (FontOptions (12.0f));
        g.drawText ("one finger, big chords", titleArea.translated (170, 6), Justification::centredLeft);
    }

    // chord display
    {
        auto r = displayArea.toFloat();
        g.setColour (Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (r, 18.0f);
        const int slot = proc.engine.uiSlot.load();
        const auto accent = slot >= 0 ? pop::slotColour (slot) : pop::slotColour (proc.engine.uiChordType.load());
        g.setColour (accent.withAlpha (0.25f + 0.5f * pulse));
        g.drawRoundedRectangle (r, 18.0f, 2.0f + 3.0f * pulse);

        const bool playing = (notesLo | notesHi) != 0 || proc.engine.uiHeld.load();
        const int root = proc.engine.uiChordRoot.load();
        const String name = (playing && root >= 0)
                              ? String (chords::chordName (root, proc.engine.uiChordType.load()))
                              : String ("...");

        g.setFont (FontOptions (52.0f + 10.0f * pulse, Font::bold));
        g.setColour (accent.withAlpha (0.35f * pulse));
        g.drawFittedText (name, r.reduced (10).translated (0, -8).toNearestInt().expanded (4), Justification::centred, 1);
        g.setColour (playing ? Colours::white : pop::textDim.withAlpha (0.6f));
        g.drawFittedText (name, r.reduced (10).translated (0, -8).toNearestInt(), Justification::centred, 1);

        g.setFont (FontOptions (13.0f));
        g.setColour (pop::textDim);
        const int mode = getChoice ("mode");
        String sub = mode == ChordEngine::ChordMode ? "play any note"
                   : mode == ChordEngine::KeysMode  ? "white keys from middle C"
                                                    : "tap any key to step";
        if (playing && slot >= 0) sub = "chord " + String (slot + 1);
        g.drawText (sub, r.removeFromBottom (36), Justification::centred);
    }

    // preset header in progression modes
    if (getChoice ("mode") != ChordEngine::ChordMode)
    {
        const bool custom = isCustom();
        const String progName = custom ? String ("Custom")
                                       : String (chords::progressions()[(size_t) getChoice ("preset")].name);
        const String vibe = custom ? String ("drag chords in, drag out to remove")
                                   : String (chords::progressions()[(size_t) getChoice ("preset")].vibe);
        auto panelArea = rightPanel;
        auto bar = panelArea.removeFromTop (44).reduced (50, 0).toFloat();
        g.setColour (Colours::black.withAlpha (0.3f));
        g.fillRoundedRectangle (bar.reduced (0, 3), 10.0f);
        g.setColour (Colours::white);
        g.setFont (FontOptions (20.0f, Font::bold));
        g.drawText (progName, bar, Justification::centred);
        g.setColour (pop::textDim);
        g.setFont (FontOptions (13.0f, Font::italic));
        if (! custom)
            g.drawFittedText (vibe + "  -  in " + chords::noteName (getChoice ("key")),
                              rightPanel.withY (rightPanel.getY() + 46).withHeight (26).withTrimmedRight (212),
                              Justification::centredLeft, 1);
    }

    // Chord Lab panel
    {
        auto r = labArea.toFloat();
        g.setColour (Colours::black.withAlpha (0.28f));
        g.fillRoundedRectangle (r, 16.0f);
        g.setColour (Colours::white.withAlpha (0.06f));
        g.drawRoundedRectangle (r, 16.0f, 1.0f);

        auto header = labArea.reduced (14, 8).removeFromTop (18);
        g.setFont (FontOptions (13.0f, Font::bold));
        g.setColour (pop::yellow);
        g.drawText ("CHORD LAB", header, Justification::centredLeft);
        g.setFont (FontOptions (12.0f));
        g.setColour (pop::textDim);
        if (isCustom() && lastRecipe.isNotEmpty())
            g.setColour (pop::pink.brighter (0.3f));
        g.drawText (isCustom() ? (lastRecipe.isNotEmpty() ? "rolled  " + lastRecipe
                                                          : String ("pick a root + type, then drag any chord onto a Custom slot"))
                               : "click to listen  -  switch to Custom (or Copy to Custom) to build your own",
                    header.withTrimmedLeft (90), Justification::centredLeft);
    }

    if (deleteHover)
    {
        g.setColour (pop::pink.withAlpha (0.18f));
        g.fillRect (getLocalBounds());
        g.setColour (Colours::white);
        g.setFont (FontOptions (16.0f, Font::bold));
        g.drawText ("release to remove chord", displayArea.withY (displayArea.getBottom() - 4).withHeight (20).expanded (40, 0),
                    Justification::centred);
    }

    // particles
    for (const auto& p : particles)
    {
        g.setColour (p.c.withAlpha (jlimit (0.0f, 1.0f, p.life) * 0.8f));
        g.fillEllipse (p.x - p.size * 0.5f, p.y - p.size * 0.5f, p.size, p.size);
    }

    // keyboard
    const int slot = proc.engine.uiSlot.load();
    const auto litCol = slot >= 0 ? pop::slotColour (slot) : pop::slotColour (proc.engine.uiChordType.load());
    auto isOn = [this] (int n) { return n < 64 ? ((notesLo >> n) & 1) != 0 : ((notesHi >> (n - 64)) & 1) != 0; };

    for (int pass = 0; pass < 2; ++pass)
    {
        for (int n = 36; n <= 96; ++n)
        {
            bool black = false;
            auto r = keyRect (n, black);
            if (black != (pass == 1)) continue;
            r = r.reduced (black ? 0.0f : 1.0f, 0.0f);
            const bool on = isOn (n);

            if (! black)
            {
                g.setColour (on ? litCol : Colour (0xffeee8ff));
                g.fillRoundedRectangle (r, 4.0f);
                if (n == 60)
                {
                    g.setColour (Colour (0xff6b5a99));
                    g.fillEllipse (r.getCentreX() - 3, r.getBottom() - 12, 6, 6);
                }
            }
            else
            {
                g.setColour (on ? litCol.brighter (0.2f) : Colour (0xff1c1233));
                g.fillRoundedRectangle (r, 3.0f);
            }
            if (on)
            {
                g.setColour (litCol.withAlpha (0.4f));
                g.fillRoundedRectangle (r.expanded (2.0f, 0.0f).withY (r.getY() - 6).withHeight (6), 2.0f);
            }
        }
    }
}
