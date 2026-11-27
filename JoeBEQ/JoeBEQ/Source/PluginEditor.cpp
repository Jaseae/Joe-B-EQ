#include "PluginEditor.h"

namespace swamp
{
    // Dark streaming-room palette (names kept from earlier versions)
    const juce::Colour deepGreen  (0xff14161a);   // charcoal
    const juce::Colour bogGreen   (0xff3a2a2e);   // grid lines
    const juce::Colour mossLight  (0xffff6a3d);   // lava orange
    const juce::Colour mossDark   (0xff8a2a22);   // dark red
    const juce::Colour mud        (0xff2a1214);   // dark maroon
    const juce::Colour mudLight   (0xffb0b4bc);   // cool grey
    const juce::Colour firefly    (0xffffd2a8);   // warm highlight
    const juce::Colour lilyPad    (0xffe9eaee);   // off-white
    const juce::Colour candyRed   (0xffe0372f);   // headphone red
    const juce::Colour gold       (0xffff9a3d);

    const char* bandNames[SwampEQProcessor::numBands] = { "LOW SHELF", "LOW MID", "HIGH MID", "HIGH SHELF" };
    const char* knobNames[3] = { "Freq", "Gain", "Q" };
}

// ---------------------------------------------------------------- look and feel
SwampLookAndFeel::SwampLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, swamp::firefly);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, swamp::mossLight);
}

void SwampLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                         float pos, float startAngle, float endAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (8.0f);
    const float r = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);

    // value arc (glowing slime)
    juce::Path track, value;
    track.addCentredArc (c.x, c.y, r + 2.0f, r + 2.0f, 0.0f, startAngle, endAngle, true);
    value.addCentredArc (c.x, c.y, r + 2.0f, r + 2.0f, 0.0f, startAngle, angle, true);
    g.setColour (swamp::mud);
    g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (swamp::firefly.withAlpha (0.9f));
    g.strokePath (value, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // mossy body
    const auto body = juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c);
    g.setGradientFill (juce::ColourGradient (swamp::mossLight, c.x - r * 0.5f, c.y - r * 0.6f,
                                             swamp::mossDark, c.x + r, c.y + r, true));
    g.fillEllipse (body);
    // fluffy white trim ring
    g.setColour (swamp::lilyPad);
    g.drawEllipse (body.reduced (1.0f), 3.5f);
    g.setColour (swamp::mud);
    g.drawEllipse (body.expanded (1.5f), 1.5f);

    // little red holly berries
    g.setColour (swamp::candyRed.withAlpha (0.85f));
    for (int i = 0; i < 3; ++i)
    {
        const float a = (float) i * 2.094f + 0.9f;
        g.fillEllipse (c.x + std::cos (a) * r * 0.5f - 2.5f, c.y + std::sin (a) * r * 0.5f - 2.5f, 5.0f, 5.0f);
    }

    // pointer
    juce::Path p;
    p.addRoundedRectangle (-2.5f, -r + 3.0f, 5.0f, r * 0.45f, 2.0f);
    g.setColour (swamp::deepGreen);
    g.fillPath (p, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
}

// ---------------------------------------------------------------- editor
SwampEQEditor::SwampEQEditor (SwampEQProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    auto setup = [this] (Knob& k, const juce::String& paramID, const juce::String& text)
    {
        k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 16);
        k.slider.setLookAndFeel (&laf);
        k.slider.setDoubleClickReturnValue (true, k.slider.getValue());
        addAndMakeVisible (k.slider);

        k.label.setText (text, juce::dontSendNotification);
        k.label.setJustificationType (juce::Justification::centred);
        k.label.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        addAndMakeVisible (k.label);

        k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            proc.apvts, paramID, k.slider);
    };

    for (int b = 0; b < SwampEQProcessor::numBands; ++b)
    {
        setup (knobs[(size_t) (b * 3 + 0)], SwampEQProcessor::paramId (b, "freq"), "Freq");
        setup (knobs[(size_t) (b * 3 + 1)], SwampEQProcessor::paramId (b, "gain"), "Gain");
        setup (knobs[(size_t) (b * 3 + 2)], SwampEQProcessor::paramId (b, "q"),    "Q");
    }
    setup (knobs.back(), "out", "Output");

    setSize (840, 640);
    startTimerHz (30);
}

SwampEQEditor::~SwampEQEditor()
{
    for (auto& k : knobs)
        k.slider.setLookAndFeel (nullptr);
}

void SwampEQEditor::timerCallback()
{
    phase += 0.03f;
    repaint();
}

void SwampEQEditor::resized()
{
    graphArea = juce::Rectangle<int> (30, 90, getWidth() - 60, 220);

    const int top = 350;
    const int cols = SwampEQProcessor::numBands + 1;
    const int colW = (getWidth() - 40) / cols;
    const int rowH = 96;

    for (int b = 0; b < SwampEQProcessor::numBands; ++b)
        for (int k = 0; k < 3; ++k)
        {
            auto cell = juce::Rectangle<int> (20 + b * colW, top + k * rowH, colW, rowH);
            auto& knob = knobs[(size_t) (b * 3 + k)];
            knob.label.setBounds (cell.removeFromTop (14));
            knob.slider.setBounds (cell);
        }

    auto cell = juce::Rectangle<int> (20 + 4 * colW, top + rowH, colW, rowH);
    knobs.back().label.setBounds (cell.removeFromTop (14));
    knobs.back().slider.setBounds (cell);
}

void SwampEQEditor::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // swamp water gradient
    g.setGradientFill (juce::ColourGradient (swamp::deepGreen, 0.0f, 0.0f,
                                             swamp::mud, 0.0f, bounds.getBottom(), false));
    g.fillAll();

    // warm glow along the bottom, like a lamp in a dark room
    g.setGradientFill (juce::ColourGradient (swamp::mossLight.withAlpha (0.0f), 0.0f, bounds.getBottom() - 160.0f,
                                             swamp::mossLight.withAlpha (0.18f), 0.0f, bounds.getBottom(), false));
    g.fillRect (0.0f, bounds.getBottom() - 160.0f, bounds.getWidth(), 160.0f);

    // title
    g.setColour (swamp::mossLight);
    g.setFont (juce::FontOptions (38.0f, juce::Font::bold));
    g.drawText ("JOE BEQ", 30, 26, 400, 40, juce::Justification::centredLeft);
    g.setColour (swamp::mudLight);
    g.setFont (juce::FontOptions (14.0f, juce::Font::italic));
    g.drawText ("four-band equalizer, studio edition", 32, 66, 500, 20,
                juce::Justification::centredLeft);

    // headphones icon next to the title
    {
        const float cx = 285.0f, cy = 52.0f, rad = 32.0f;
        juce::Path band;
        band.addCentredArc (cx, cy, rad, rad, 0.0f, -1.9f, 1.9f, true);
        g.setColour (swamp::mudLight);
        g.strokePath (band, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        for (int side = -1; side <= 1; side += 2)
        {
            const float ex = cx + (float) side * rad * std::sin (1.9f);
            const float ey = cy - rad * std::cos (1.9f);
            const auto cup = juce::Rectangle<float> (16.0f, 28.0f).withCentre ({ ex, ey });
            g.setColour (swamp::candyRed);
            g.fillRoundedRectangle (cup, 6.0f);
            g.setColour (swamp::mud);
            g.drawRoundedRectangle (cup, 6.0f, 2.0f);
        }
    }

    // pulsing ON AIR light
    {
        const float pulse = 0.65f + 0.35f * std::sin (phase * 2.5f);
        const auto box = juce::Rectangle<float> (getWidth() - 140.0f, 30.0f, 108.0f, 34.0f);
        g.setColour (swamp::candyRed.withAlpha (0.2f * pulse));
        g.fillRoundedRectangle (box.expanded (6.0f), 12.0f);
        g.setColour (swamp::candyRed.withAlpha (0.55f + 0.45f * pulse));
        g.fillRoundedRectangle (box, 8.0f);
        g.setColour (swamp::lilyPad);
        g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
        g.drawText ("ON AIR", box, juce::Justification::centred);
    }

    // graph panel
    g.setColour (swamp::deepGreen.withAlpha (0.85f));
    g.fillRoundedRectangle (graphArea.toFloat(), 10.0f);
    g.setColour (swamp::mud);
    g.drawRoundedRectangle (graphArea.toFloat(), 10.0f, 3.0f);

    const auto ga = graphArea.toFloat().reduced (4.0f);

    // grid
    g.setColour (swamp::bogGreen.withAlpha (0.6f));
    const float gridFreqs[] = { 50, 100, 200, 500, 1000, 2000, 5000, 10000 };
    for (float f : gridFreqs)
    {
        const float xp = ga.getX() + ga.getWidth() * std::log10 (f / 20.0f) / 3.0f;
        g.drawVerticalLine ((int) xp, ga.getY(), ga.getBottom());
    }
    for (int db = -12; db <= 12; db += 6)
    {
        const float yp = juce::jmap ((float) db, -18.0f, 18.0f, ga.getBottom(), ga.getY());
        g.setColour (db == 0 ? swamp::mossDark : swamp::bogGreen.withAlpha (0.6f));
        g.drawHorizontalLine ((int) yp, ga.getX(), ga.getRight());
    }

    // response curve
    const double sr = proc.getSampleRate() > 0 ? proc.getSampleRate() : 44100.0;
    juce::dsp::IIR::Coefficients<float>::Ptr coeffs[SwampEQProcessor::numBands];
    for (int b = 0; b < SwampEQProcessor::numBands; ++b)
        coeffs[b] = SwampEQProcessor::makeCoeffs (
            b, sr,
            proc.apvts.getRawParameterValue (SwampEQProcessor::paramId (b, "freq"))->load(),
            proc.apvts.getRawParameterValue (SwampEQProcessor::paramId (b, "gain"))->load(),
            proc.apvts.getRawParameterValue (SwampEQProcessor::paramId (b, "q"))->load());

    juce::Path curve;
    const int steps = (int) ga.getWidth();
    for (int i = 0; i <= steps; ++i)
    {
        const double f = 20.0 * std::pow (1000.0, (double) i / (double) steps);
        double db = 0.0;
        for (auto& c : coeffs)
            db += 20.0 * std::log10 (juce::jmax (1.0e-5, c->getMagnitudeForFrequency (f, sr)));

        const float yp = juce::jlimit (ga.getY(), ga.getBottom(),
                                       juce::jmap ((float) db, -18.0f, 18.0f, ga.getBottom(), ga.getY()));
        if (i == 0) curve.startNewSubPath (ga.getX(), yp);
        else        curve.lineTo (ga.getX() + (float) i, yp);
    }

    juce::Path fill (curve);
    const float zeroY = juce::jmap (0.0f, -18.0f, 18.0f, ga.getBottom(), ga.getY());
    fill.lineTo (ga.getRight(), zeroY);
    fill.lineTo (ga.getX(), zeroY);
    fill.closeSubPath();
    g.setColour (swamp::mossLight.withAlpha (0.22f));
    g.fillPath (fill);
    g.setColour (swamp::firefly);
    g.strokePath (curve, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // band headers
    const int colW = (getWidth() - 40) / (SwampEQProcessor::numBands + 1);
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    for (int b = 0; b < SwampEQProcessor::numBands; ++b)
    {
        g.setColour (swamp::mossLight);
        g.drawText (swamp::bandNames[b], 20 + b * colW, 322, colW, 20, juce::Justification::centred);
    }
    g.drawText ("OUT", 20 + 4 * colW, 322, colW, 20, juce::Justification::centred);

    // slow lava-lamp blobs drifting up and down (drawn last, very faint)
    for (int i = 0; i < 7; ++i)
    {
        const float fi = (float) i;
        const float bx = bounds.getWidth() * (0.08f + 0.14f * fi);
        const float by = bounds.getHeight() * (0.5f + 0.45f * std::sin (phase * 0.18f + fi * 1.7f));
        const float br = 22.0f + 5.0f * fi;
        g.setGradientFill (juce::ColourGradient (swamp::mossLight.withAlpha (0.16f), bx, by,
                                                 swamp::mossLight.withAlpha (0.0f), bx + br, by + br, true));
        g.fillEllipse (bx - br, by - br, br * 2.0f, br * 2.0f);
    }
}
