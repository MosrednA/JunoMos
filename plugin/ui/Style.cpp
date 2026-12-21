#include "Style.h"

#include "PanelFonts.h"

#include <array>

namespace panel
{
Faces::Faces()
    : bold (juce::Typeface::createSystemTypefaceFor (panelFonts::LexendSemiBold_ttf, panelFonts::LexendSemiBold_ttfSize)),
      regular (juce::Typeface::createSystemTypefaceFor (panelFonts::LexendRegular_ttf, panelFonts::LexendRegular_ttfSize))
{
}

juce::Font lettering (float height)
{
    return juce::Font (juce::FontOptions (juce::SharedResourcePointer<Faces>()->bold).withHeight (height));
}

juce::Font sentence (float height)
{
    return juce::Font (juce::FontOptions (juce::SharedResourcePointer<Faces>()->regular).withHeight (height));
}

void drawGlow (juce::Graphics& g, juce::Rectangle<float> shape, float corner, juce::Colour colour, float reach, float strength)
{
    // Layers that each add a little: the light falls off as they end.
    constexpr int layers = 6;
    g.setColour (colour.withAlpha (strength / static_cast<float> (layers)));

    for (int i = 1; i <= layers; ++i)
    {
        const float out = reach * static_cast<float> (i) / static_cast<float> (layers);
        g.fillRoundedRectangle (shape.expanded (out), corner + out);
    }
}

void drawLight (juce::Graphics& g, juce::Point<float> centre, float radius, juce::Colour core, juce::Colour glow)
{
    const auto disc = juce::Rectangle<float> (2.0f * radius, 2.0f * radius).withCentre (centre);
    drawGlow (g, disc, radius, glow, radius, 0.6f);
    g.setGradientFill (juce::ColourGradient (core.brighter (0.8f), centre.x, centre.y - 0.2f * radius, core, centre.x + radius, centre.y, true));
    g.fillEllipse (disc);
}

void drawDarkLight (juce::Graphics& g, juce::Point<float> centre, float radius, juce::Colour colour)
{
    const auto disc = juce::Rectangle<float> (2.0f * radius, 2.0f * radius).withCentre (centre);
    g.setColour (colour);
    g.fillEllipse (disc);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.drawEllipse (disc, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.16f));
    g.fillEllipse (disc.withSizeKeepingCentre (radius * 0.6f, radius * 0.6f).translated (-0.2f * radius, -0.25f * radius));
}

void drawCap (juce::Graphics& g, juce::Rectangle<float> face, juce::Colour colour, bool lit, bool highlighted)
{
    constexpr float corner = 2.5f;
    const auto tone = highlighted ? colour.brighter (0.12f) : colour;
    const auto centre = face.getCentre();

    // Lit it is brightest in the middle, where the lamp is; not lit it takes
    // the light of the room from above.
    if (lit)
        g.setGradientFill (juce::ColourGradient (tone.brighter (0.35f), centre.x, centre.y, tone, face.getRight(), face.getBottom(), true));
    else
        g.setGradientFill (juce::ColourGradient::vertical (tone.brighter (0.14f), face.getY(), tone.darker (0.16f), face.getBottom()));

    g.fillRoundedRectangle (face, corner);
    g.setColour (juce::Colours::white.withAlpha (lit ? 0.5f : 0.35f));
    g.drawRoundedRectangle (face.reduced (0.5f), corner, 0.9f);
    g.setColour (juce::Colours::black.withAlpha (0.14f));
    g.drawRoundedRectangle (face.reduced (2.2f), corner * 0.6f, 0.9f);
}

void drawGlass (juce::Graphics& g, juce::Rectangle<float> area, bool highlighted)
{
    constexpr float corner = 3.0f;
    const auto glass = area.reduced (1.0f);

    g.setGradientFill (juce::ColourGradient::vertical (colour::glass, glass.getY(), colour::glassLit, glass.getBottom()));
    g.fillRoundedRectangle (glass, corner);
    g.setColour (juce::Colours::black.withAlpha (0.75f));
    g.drawRoundedRectangle (glass, corner, 1.6f);
    g.setColour (highlighted ? colour::glassText.withAlpha (0.55f) : colour::frame.withAlpha (0.8f));
    g.drawRoundedRectangle (area.reduced (0.5f), corner + 0.5f, 1.0f);
}

void drawGrain (juce::Graphics& g, juce::Rectangle<int> area)
{
    // Brushed from side to side: noise that runs on for a while along each
    // line. The same every time, and a software image: a tile of a few
    // kilobytes that belongs to no window.
    static const auto tile = []
    {
        constexpr int side = 128;
        juce::Image image (juce::Image::ARGB, side, side, true, juce::SoftwareImageType());
        juce::Random random (60);

        constexpr int run = 24;

        for (int y = 0; y < side; ++y)
        {
            std::array<float, side> noise;

            for (auto& value : noise)
                value = random.nextFloat() - 0.5f;

            for (int x = 0; x < side; ++x)
            {
                float streak = 0.0f;

                for (int i = 0; i < run; ++i)
                    streak += noise[static_cast<size_t> ((x + i) % side)];

                const float value = 0.05f * noise[static_cast<size_t> (x)] + 0.035f * streak;
                image.setPixelAt (x, y, (value > 0.0f ? juce::Colours::white : juce::Colours::black).withAlpha (juce::jmin (0.1f, std::abs (value) * 0.2f)));
            }
        }

        return image;
    }();

    g.setTiledImageFill (tile, 0, 0, 1.0f);
    g.fillRect (area);
}

void drawSection (juce::Graphics& g, juce::Rectangle<int> bounds, const Accent& accent, const juce::String& title, int markWidth)
{
    const auto area = bounds.toFloat().reduced (0.5f);
    const auto band = bounds.withHeight (bandHeight);

    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (area.expanded (1.0f), sectionCorner + 1.0f);
    g.setColour (colour::section.overlaidWith (accent.band.withAlpha (0.05f)));
    g.fillRoundedRectangle (area, sectionCorner);

    juce::Path top;
    top.addRoundedRectangle (area.getX(), area.getY(), area.getWidth(), static_cast<float> (bandHeight) - 0.5f,
                             sectionCorner, sectionCorner, true, true, false, false);
    g.setGradientFill (juce::ColourGradient::vertical (accent.band.brighter (0.12f), area.getY(), accent.band.darker (0.12f), static_cast<float> (band.getBottom())));
    g.fillPath (top);

    g.setColour (accent.frame);
    g.fillRect (area.getX(), static_cast<float> (band.getBottom()) - 1.0f, area.getWidth(), 1.0f);
    g.drawRoundedRectangle (area, sectionCorner, 1.2f);

    const auto face = lettering (13.5f).withExtraKerningFactor (0.07f);
    const int nameWidth = juce::GlyphArrangement::getStringWidthInt (face, title);
    constexpr int clearOfMark = 6;
    const bool tooClose = markWidth > 0 && band.getCentreX() + nameWidth / 2 > band.getRight() - markWidth - clearOfMark;
    const auto nameArea = tooClose ? band.withTrimmedRight (markWidth) : band;

    g.setColour (accent.name);
    g.setFont (face);
    g.drawText (title, nameArea, juce::Justification::centred, false);

    // The lines to both sides, where there is room for one.
    constexpr float ruleInset = 8.0f;
    constexpr float ruleGap = 9.0f;
    constexpr float shortest = 7.0f;
    const float ruleY = static_cast<float> (band.getCentreY()) - 1.0f;
    const float nameLeft = static_cast<float> (nameArea.getCentreX() - nameWidth / 2) - ruleGap;
    const float nameRight = static_cast<float> (nameArea.getCentreX() + nameWidth / 2) + ruleGap;
    const float left = static_cast<float> (band.getX()) + ruleInset;
    const float right = static_cast<float> (band.getRight() - markWidth) - ruleInset + 2.0f;

    for (const auto& [from, to] : { std::pair { left, nameLeft }, std::pair { nameRight, right } })
    {
        if (to - from < shortest)
            continue;

        const juce::Rectangle<float> rule (from, ruleY, to - from, 1.8f);
        drawGlow (g, rule, 0.9f, accent.glow, 2.0f, 0.22f);
        g.setColour (accent.rule);
        g.fillRoundedRectangle (rule, 0.9f);
    }
}
}
