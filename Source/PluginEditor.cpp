#include "PluginEditor.h"

namespace
{
using juce::Colour;
using juce::Graphics;
using juce::Rectangle;
using Show = std::function<void(const juce::String&)>;
using RP = juce::RangedAudioParameter;

// Everything is designed in a 1590 x 989 space and scaled to the window.
constexpr float kW = 1590.0f, kH = 989.0f;

const Colour kAmber(0xffffa13a), kCream(0xfff0dfbd), kDim(0xffc2a77e);
const Colour kCopper(0xff9a5729);
const Rectangle<float> kLcd(668, 76, 354, 57), kLcd2(730, 585, 160, 43);
const Rectangle<float> kDial(1214, 46, 228, 104);
const float kPx = 1328.0f, kPy = 160.0f;   // VU needle pivot

juce::String u8(const char* s) { return juce::String(juce::CharPointer_UTF8(s)); }

juce::Font fnt(float h, bool bold = true, float hs = 0.82f, float kern = 0.05f,
               bool italic = false)
{
    juce::Font f(juce::FontOptions(
        h, (bold ? juce::Font::bold : 0) | (italic ? juce::Font::italic : 0)));
    static const juce::String face = []
    {
        const auto names = juce::Font::findAllTypefaceNames();

        for (const char* candidate : { "Bahnschrift", "Segoe UI", "Avenir Next Condensed",
                                       "Avenir Next", "Helvetica Neue", "Lucida Grande" })
            if (names.contains(candidate))
                return juce::String(candidate);

        return juce::Font::getDefaultSansSerifFontName();
    }();

    f.setTypefaceName(face);
    f.setHorizontalScale(hs);
    f.setExtraKerningFactor(kern);
    return f;
}

float textWidth(const juce::Font& f, const juce::String& s)
{
    juce::GlyphArrangement ga;
    ga.addLineOfText(f, s, 0, 0);
    return ga.getBoundingBox(0, -1, true).getWidth();
}

void txt(Graphics& g, const juce::String& s, Rectangle<float> r, const juce::Font& f,
         Colour c, juce::Justification j = juce::Justification::centred)
{
    g.setFont(f);
    g.setColour(c);
    g.drawText(s, r, j, false);
}

void glowTxt(Graphics& g, const juce::String& s, Rectangle<float> r, const juce::Font& f,
             Colour c, juce::Justification j = juce::Justification::centred)
{
    for (int i = 0; i < 4; ++i)
        txt(g, s, r.translated(i & 1 ? 1.5f : -1.5f, i & 2 ? 1.5f : -1.5f), f,
            c.withAlpha(0.17f), j);

    txt(g, s, r, f, c, j);
}

// ---------------------------------------------------------------- parts

void screw(Graphics& g, float x, float y, float r, float rot)
{
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.fillEllipse(x - r, y - r + 1.5f, 2 * r, 2 * r);
    g.setGradientFill(juce::ColourGradient(Colour(0xffa6a193), x - r * 0.6f, y - r * 0.6f,
                                           Colour(0xff2b2924), x + r, y + r, true));
    g.fillEllipse(x - r, y - r, 2 * r, 2 * r);
    g.setColour(Colour(0xff0f0d0a));
    g.drawLine(x - std::cos(rot) * r * 0.75f, y - std::sin(rot) * r * 0.75f,
               x + std::cos(rot) * r * 0.75f, y + std::sin(rot) * r * 0.75f, 1.8f);
}

void panel(Graphics& g, Rectangle<float> r, const juce::String& title, juce::Random& rnd)
{
    g.setColour(juce::Colours::black.withAlpha(0.45f));
    g.fillRoundedRectangle(r.translated(0, 4).expanded(2), 10);
    g.setGradientFill(juce::ColourGradient(Colour(0xff493324), r.getX(), r.getY(),
                                           Colour(0xff211711), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle(r, 9);

    // Fine brushed-metal grain: restrained horizontal highlights, kept behind controls.
    for (float y = r.getY() + 38.0f; y < r.getBottom() - 8.0f; y += 5.0f)
    {
        const float alpha = (std::fmod(y - r.getY(), 20.0f) < 1.0f) ? 0.045f : 0.018f;
        g.setColour(Colour(0xffffd6a0).withAlpha(alpha));
        g.drawLine(r.getX() + 8.0f, y, r.getRight() - 8.0f, y, 0.7f);
    }

    // A soft inset shadow gives the faceplate a heavier, machined edge.
    g.setColour(juce::Colours::black.withAlpha(0.24f));
    g.drawRoundedRectangle(r.reduced(5.0f), 6.0f, 2.0f);

    for (int i = 0; i < 260; ++i)
    {
        g.setColour((rnd.nextBool() ? juce::Colours::white : juce::Colours::black)
                        .withAlpha(0.03f + rnd.nextFloat() * 0.07f));
        g.fillRect(r.getX() + rnd.nextFloat() * r.getWidth(),
                   r.getY() + rnd.nextFloat() * r.getHeight(),
                   1.0f + rnd.nextFloat() * 2.5f, 1.0f);
    }

    g.setColour(kCopper.withAlpha(0.62f));
    g.drawRoundedRectangle(r.reduced(1.5f), 9, 1.3f);
    g.setColour(Colour(0x38f4d2a0));
    g.drawRoundedRectangle(r.reduced(4.0f), 7, 0.8f);
    g.setColour(juce::Colours::black.withAlpha(0.78f));
    g.drawRoundedRectangle(r, 9, 1.8f);

    for (float fx : { 0.0f, 1.0f })
        for (float fy : { 0.0f, 1.0f })
            screw(g, r.getX() + 16 + fx * (r.getWidth() - 32),
                  r.getY() + 16 + fy * (r.getHeight() - 32), 7, rnd.nextFloat() * 3);

    const auto f = fnt(25, true, 0.9f, 0.2f);
    const float tw = textWidth(f, title);
    txt(g, title, { r.getX() + 36, r.getY() + 8, tw + 10, 32 }, f, kAmber,
        juce::Justification::centredLeft);
    g.setColour(kAmber.withAlpha(0.4f));
    g.drawLine(r.getX() + 36 + tw + 18, r.getY() + 25, r.getRight() - 34, r.getY() + 25, 1.2f);
}

void ticks(Graphics& g, float cx, float cy, float R)
{
    for (int i = 0; i <= 10; ++i)
    {
        const float a = juce::degreesToRadians(-135.0f + 27.0f * (float) i);
        const float s = std::sin(a), c = -std::cos(a);
        const float r1 = R + 6, r2 = R + ((i % 5 == 0) ? 17.0f : 12.0f);

        g.setColour(kAmber.withAlpha(0.22f));
        g.drawLine(cx + s * r1, cy + c * r1, cx + s * r2, cy + c * r2, 5.0f);
        g.setColour(kAmber.withAlpha(0.9f));
        g.drawLine(cx + s * r1, cy + c * r1, cx + s * r2, cy + c * r2, 2.2f);
    }
}

void drawKnob(Graphics& g, float cx, float cy, float R, float n)
{
    n = juce::jlimit(0.0f, 1.0f, n);

    // Machined outer bezel: dark steel, aged brass lip and a restrained amber index arc.
    g.setColour(juce::Colours::black.withAlpha(0.72f));
    g.fillEllipse(cx - R - 4.0f, cy - R + 3.0f, 2.0f * (R + 4.0f), 2.0f * (R + 4.0f));
    g.setGradientFill(juce::ColourGradient(Colour(0xffb18a57), cx - R, cy - R,
                                           Colour(0xff292018), cx + R, cy + R, true));
    g.fillEllipse(cx - R - 2.0f, cy - R - 2.0f, 2.0f * (R + 2.0f), 2.0f * (R + 2.0f));
    g.setColour(Colour(0xff080706));
    g.drawEllipse(cx - R, cy - R, 2.0f * R, 2.0f * R, 2.2f);

    juce::Path valueArc;
    const float arcStart = juce::degreesToRadians(-135.0f);
    const float arcEnd = juce::degreesToRadians(-135.0f + 270.0f * n);
    valueArc.addCentredArc(cx, cy, R * 1.10f, R * 1.10f, 0.0f, arcStart, arcEnd, true);
    g.setColour(kAmber.withAlpha(0.12f));
    g.strokePath(valueArc, juce::PathStrokeType(R * 0.22f, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));
    g.setColour(kAmber.withAlpha(0.95f));
    g.strokePath(valueArc, juce::PathStrokeType(R * 0.055f, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));

    // Deep graphite sidewall and fine knurling.
    g.setGradientFill(juce::ColourGradient(Colour(0xff5d574d), cx - R * 0.55f, cy - R,
                                           Colour(0xff100e0b), cx + R * 0.55f, cy + R, false));
    g.fillEllipse(cx - R * 0.96f, cy - R * 0.96f, 1.92f * R, 1.92f * R);
    for (int i = 0; i < 64; ++i)
    {
        const float a = juce::MathConstants<float>::twoPi * (float)i / 64.0f;
        const float sn = std::sin(a), cs = std::cos(a);
        g.setColour(juce::Colours::black.withAlpha(0.58f));
        g.drawLine(cx + sn * R * 0.82f, cy - cs * R * 0.82f,
                   cx + sn * R * 0.94f, cy - cs * R * 0.94f, R * 0.045f);
        if ((i % 4) == 0)
        {
            g.setColour(Colour(0xffc7a77a).withAlpha(0.32f));
            g.drawLine(cx + sn * R * 0.84f, cy - cs * R * 0.84f,
                       cx + sn * R * 0.92f, cy - cs * R * 0.92f, R * 0.025f);
        }
    }

    // Raised brushed-aluminium cap with concentric lathe marks.
    const float fr = R * 0.75f;
    g.setGradientFill(juce::ColourGradient(Colour(0xffc0b5a1), cx - fr * 0.45f, cy - fr * 0.62f,
                                           Colour(0xff25221d), cx + fr * 0.58f, cy + fr * 0.78f, true));
    g.fillEllipse(cx - fr, cy - fr, 2.0f * fr, 2.0f * fr);
    g.setColour(Colour(0xff0b0907).withAlpha(0.85f));
    g.drawEllipse(cx - fr, cy - fr, 2.0f * fr, 2.0f * fr, 1.5f);
    // Fine double-machined rim: a crisp highlight and a darker inner bevel.
    g.setColour(Colour(0xffeee0c4).withAlpha(0.34f));
    g.drawEllipse(cx - fr + 1.8f, cy - fr + 1.8f, 2.0f * (fr - 1.8f),
                  2.0f * (fr - 1.8f), 0.75f);
    g.setColour(Colour(0xff090806).withAlpha(0.42f));
    g.drawEllipse(cx - fr + 3.2f, cy - fr + 3.2f, 2.0f * (fr - 3.2f),
                  2.0f * (fr - 3.2f), 0.7f);

    for (int k = 1; k <= 6; ++k)
    {
        const float rr = fr * (float)k / 7.0f;
        g.setColour(juce::Colours::white.withAlpha(k % 2 == 0 ? 0.075f : 0.035f));
        g.drawEllipse(cx - rr, cy - rr, 2.0f * rr, 2.0f * rr, 0.8f);
    }

    // Warm reflection, like a studio lamp falling across worn metal.
    g.setGradientFill(juce::ColourGradient(Colour(0x66ffe0a6), cx - fr * 0.35f, cy - fr * 0.55f,
                                           Colour(0x00ffe0a6), cx + fr * 0.18f, cy + fr * 0.22f, true));
    g.fillEllipse(cx - fr * 0.82f, cy - fr * 0.82f, fr * 1.64f, fr * 1.64f);

    // Recessed pointer channel and luminous copper index.
    const float a = juce::degreesToRadians(-135.0f + 270.0f * n);
    const float sn = std::sin(a), cs = -std::cos(a);
    g.setColour(Colour(0xff090806));
    g.drawLine(cx + sn * R * 0.16f, cy + cs * R * 0.16f,
               cx + sn * R * 0.67f, cy + cs * R * 0.67f, R * 0.19f);
    g.setColour(kAmber.withAlpha(0.34f));
    g.drawLine(cx + sn * R * 0.18f, cy + cs * R * 0.18f,
               cx + sn * R * 0.70f, cy + cs * R * 0.70f, R * 0.12f);
    g.setColour(Colour(0xffffd18a));
    g.drawLine(cx + sn * R * 0.20f, cy + cs * R * 0.20f,
               cx + sn * R * 0.68f, cy + cs * R * 0.68f, R * 0.055f);

    // Small central hub gives the knob a physical, assembled-hardware finish.
    const float hub = R * 0.105f;
    g.setGradientFill(juce::ColourGradient(Colour(0xffd5bd91), cx - hub, cy - hub,
                                           Colour(0xff4a3825), cx + hub, cy + hub, true));
    g.fillEllipse(cx - hub, cy - hub, 2.0f * hub, 2.0f * hub);
    g.setColour(Colour(0xff120e09));
    g.drawEllipse(cx - hub, cy - hub, 2.0f * hub, 2.0f * hub, 1.0f);
    g.setColour(juce::Colours::white.withAlpha(0.22f));
    g.drawLine(cx - hub * 0.45f, cy - hub * 0.38f, cx + hub * 0.30f, cy - hub * 0.38f, 0.8f);
}

void drawSlot(Graphics& g, Rectangle<float> r)
{
    const float rad = juce::jmin(r.getWidth(), r.getHeight()) * 0.45f;
    g.setColour(Colour(0x30ffffff));
    g.drawRoundedRectangle(r.expanded(1.5f), rad, 1.2f);
    g.setColour(Colour(0xff060504));
    g.fillRoundedRectangle(r, rad);
}

void drawCap(Graphics& g, Rectangle<float> r)
{
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.fillRoundedRectangle(r.translated(0, 3).expanded(1), r.getHeight() * 0.2f);

    juce::ColourGradient cg(Colour(0xfff2e2b8), r.getX(), r.getY(),
                            Colour(0xff7d6540), r.getX(), r.getBottom(), false);
    cg.addColour(0.45, Colour(0xffc9ad76));
    g.setGradientFill(cg);
    g.fillRoundedRectangle(r, r.getHeight() * 0.2f);

    g.setColour(Colour(0xff2a1f10));
    g.drawRoundedRectangle(r, r.getHeight() * 0.2f, 1.3f);

    for (float f : { 0.42f, 0.6f })
    {
        g.setColour(Colour(0x66000000));
        g.drawLine(r.getX() + r.getWidth() * 0.1f, r.getY() + r.getHeight() * f,
                   r.getRight() - r.getWidth() * 0.1f, r.getY() + r.getHeight() * f, 1.4f);
    }

    g.setColour(Colour(0x66ffffff));
    g.drawLine(r.getX() + 4, r.getY() + 2, r.getRight() - 4, r.getY() + 2, 1.2f);
}

void drawPill(Graphics& g, Rectangle<float> r, const juce::String& label, bool on)
{
    if (on)
    {
        g.setColour(kAmber.withAlpha(0.22f));
        g.fillRoundedRectangle(r.expanded(5), 10);
    }

    g.setGradientFill(juce::ColourGradient(on ? Colour(0xffffc065) : Colour(0xff1f1c17), r.getX(), r.getY(),
                                           on ? Colour(0xffe6881f) : Colour(0xff0f0d0a), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle(r, 6);
    g.setColour(on ? Colour(0xffffd28a) : Colour(0xff3d372d));
    g.drawRoundedRectangle(r, 6, 1.6f);

    txt(g, label, r, fnt(r.getHeight() * 0.5f, true, 0.85f, 0.08f),
        on ? Colour(0xff2a1704) : kDim);
}

float dbToAngle(float db)
{
    static const float D[] = { -20, -10, -7, -5, -3, 0, 3 };
    static const float A[] = { -50, -36, -26, -15, 2, 17, 34 };

    if (db <= D[0]) return A[0];
    if (db >= D[6]) return A[6];

    for (int i = 0; i < 6; ++i)
        if (db <= D[i + 1])
            return A[i] + (A[i + 1] - A[i]) * (db - D[i]) / (D[i + 1] - D[i]);

    return A[6];
}

// ---------------------------------------------------------------- tables

struct KnobDef { const char* id; const char* name; float cx, cy, R; const char* lo; const char* hi; };

const KnobDef kKnobs[] =
{
    { "noiseLevel", "NOISE",   160, 359, 46, "0", "100" },
    { "subLevel",   "SUB",     293, 359, 46, "0", "100" },
    { "click",      "CLICK",   426, 360, 46, "0", "100" },
    { "decay",      "DECAY",   605, 358, 52, "0.15s", "15s" },
    { "color",      "COLOR",   748, 360, 50, "0", "100" },
    { "filterFreq", "FREQ",   1210, 358, 52, "20Hz", "5kHz" },
    { "fenvAmount", "ENV AMT", 1415, 359, 48, "-100", "+100" },
    { "lfoRate",    "RATE",    693, 712, 46, "0.05", "20Hz" },
    { "lfoToAmp",   "AMP",     813, 713, 43, "0", "100" },
    { "lfoToFilter","FILT",    939, 712, 46, "0", "100" },
    { "wow",        "WOW",    1123, 599, 46, "0", "100" },
    { "flutter",    "FLUTTER", 1275, 593, 48, "0", "100" },
    { "drive",      "DRIVE",  1425, 597, 46, "0", "100" }
};

struct SlideDef { const char* id; const char* name; Rectangle<float> slot; const char* lo; const char* mid; const char* hi; };

const SlideDef kSlides[] =
{
    { "transpose",  "TRANSPOSE", { 833, 349, 91, 33 },   "-36", "0", "+36" },
    { "glide",      "GLIDE",     { 957, 349, 93, 33 },   "0",   "",  "100" },
    { "width",      "WIDTH",     { 1074, 731, 94, 29 },  "0",   "",  "100" },
    { "masterGain", "GAIN",      { 1226, 731, 92, 29 },  "-24", "",  "+12" },
    { "mix",        "MIX",       { 1379, 731, 92, 29 },  "0",   "",  "100" }
};

struct FadeDef { const char* id; const char* letter; float x; };

const FadeDef kFades[] =
{
    { "attack", "A", 124 },      { "envDecay", "D", 183 },
    { "sustain", "S", 246 },     { "release", "R", 305 },
    { "fenvAttack", "A", 380 },  { "fenvDecay", "D", 436 },
    { "fenvSustain", "S", 492 }, { "fenvRelease", "R", 548 }
};

struct PillDef { const char* id; const char* name; std::vector<juce::String> labels; std::vector<Rectangle<float>> rects; };

const std::vector<PillDef>& pillDefs()
{
    static const std::vector<PillDef> d =
    {
        { "noiseType", "NOISE", { "WHITE", "PINK", "BROWN" },
          { { 100, 228, 118, 40 }, { 226, 228, 120, 40 }, { 354, 228, 120, 40 } } },
        { "voicing", "VOICING", { "DEEP", "HOLLOW", "METAL", "WIDE", "DUB", "CUSTOM" },
          { { 543, 227, 86, 38 }, { 636, 227, 78, 38 }, { 721, 227, 76, 38 },
            { 804, 227, 76, 38 }, { 886, 227, 71, 38 }, { 965, 227, 87, 38 } } },
        { "filterType", "FILTER", { "LOW", "HIGH", "NOTCH" },
          { { 1123, 227, 109, 38 }, { 1240, 227, 122, 38 }, { 1372, 227, 120, 38 } } },
        { "lfoShape", "LFO", { "SIN", "TRI", "SQR", "SAW", "RND" },
          { { 634, 540, 62, 35 }, { 704, 540, 64, 35 }, { 776, 540, 62, 35 },
            { 846, 540, 66, 35 }, { 921, 540, 65, 35 } } }
    };
    return d;
}

juce::String idleText(juce::AudioProcessorValueTreeState& a)
{
    static const char* names[] = { "BERLIN DEEP", "HOLLOW", "METAL", "WIDE", "DUB", "CUSTOM" };
    int i = 0;

    if (auto* p = a.getParameter("voicing"))
        i = juce::jlimit(0, 5, juce::roundToInt(p->convertFrom0to1(p->getValue())));

    return juce::String::formatted("%02d - ", i + 1) + names[i];
}

juce::String lfoText(juce::AudioProcessorValueTreeState& a)
{
    auto* sy = a.getParameter("lfoSync");
    auto* dv = a.getParameter("lfoDiv");
    auto* rt = a.getParameter("lfoRate");

    if (sy == nullptr || dv == nullptr || rt == nullptr)
        return {};

    if (sy->getValue() > 0.5f)
        return u8("SYNC \xC2\xB7 ") + dv->getCurrentValueAsText().toUpperCase();

    return "FREE " + juce::String(rt->convertFrom0to1(rt->getValue()), 1) + " HZ";
}

// ---------------------------------------------------------------- controls

struct Ctl : juce::Component
{
    enum Kind { Knob, HSlide, VFade };

    Ctl(RP& prm, Kind k, juce::String nm, Rectangle<float> sb, float r, Show s)
        : p(prm), kind(k), name(std::move(nm)), src(sb), R(r),
          currentValue(prm.getValue()), show(std::move(s)),
          att(prm, [this](float newValue)
          {
              // Ignore delayed host notifications while the mouse owns the gesture.
              // The local drag value is the immediate source for the visual pointer.
              if (!isDragging)
              {
                  currentValue = juce::jlimit(0.0f, 1.0f, p.convertTo0to1(newValue));
                  repaint();
              }
          })
    {
        att.sendInitialUpdate();
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }

    void paint(Graphics& g) override
    {
        g.addTransform(juce::AffineTransform::scale(getWidth() / src.getWidth()));

        const float n = currentValue, w = src.getWidth(), h = src.getHeight();

        if (kind == Knob)
        {
            drawKnob(g, w * 0.5f, h * 0.5f, R, n);
        }
        else if (kind == HSlide)
        {
            const Rectangle<float> hs(0, 0, w, h);
            g.setGradientFill(juce::ColourGradient(Colour(0xff3d3a33), 0, 0, Colour(0xff15130f), 0, h, false));
            g.fillRoundedRectangle(hs, 9);
            g.setColour(Colour(0x30ffffff));
            g.drawRoundedRectangle(hs.reduced(1), 9, 1.2f);

            const auto sl = hs.reduced(5);
            drawSlot(g, sl);

            const float cw = 36;
            drawCap(g, { sl.getX() + 2 + n * (sl.getWidth() - 4 - cw), sl.getY() + 2, cw, sl.getHeight() - 4 });
        }
        else
        {
            const float cx = w * 0.5f, capH = 26;
            const Rectangle<float> sl(cx - 8.5f, 5, 17, h - 10);
            drawSlot(g, sl);

            const float travel = sl.getHeight() - capH - 4;
            const float cy = sl.getBottom() - 2 - capH * 0.5f - n * travel;
            const float bot = sl.getBottom() - 5;

            g.setColour(kAmber.withAlpha(0.28f));
            g.fillRoundedRectangle(cx - 3.5f, cy, 7, bot - cy, 3);
            g.setColour(kAmber.withAlpha(0.9f));
            g.fillRoundedRectangle(cx - 1.2f, cy, 2.4f, bot - cy, 1.2f);

            drawCap(g, { cx - 21, cy - capH * 0.5f, 42, capH });
        }
    }

    void mouseDown(const juce::MouseEvent&) override
    {
        att.beginGesture();
        isDragging = true;
        startN = currentValue;
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        const float fine = e.mods.isShiftDown() ? 0.2f : 1.0f;
        float d = 0.0f;

        if (kind == HSlide)      d = (float) e.getDistanceFromDragStartX() / ((float) getWidth() * 1.5f);
        else if (kind == VFade)  d = -(float) e.getDistanceFromDragStartY() / ((float) getHeight() * 0.85f);
        else                     d = -(float) e.getDistanceFromDragStartY() / 220.0f;

        setNorm(startN + d * fine, true);
    }

    void mouseUp(const juce::MouseEvent&) override
    {
        att.endGesture();
        isDragging = false;
        // Reconcile once the gesture is complete; subsequent host notifications
        // continue to keep the visual in sync with automation.
        currentValue = juce::jlimit(0.0f, 1.0f, p.getValue());
        repaint();
    }

    void mouseDoubleClick(const juce::MouseEvent&) override
    {
        setNorm(p.getDefaultValue(), false);
    }

    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        setNorm(p.getValue() + w.deltaY * 0.08f, false);
    }

private:
    void setNorm(float n, bool partOfGesture)
    {
        n = juce::jlimit(0.0f, 1.0f, n);

        if (partOfGesture) att.setValueAsPartOfGesture(p.convertFrom0to1(n));
        else               att.setValueAsCompleteGesture(p.convertFrom0to1(n));

        // The drag calculation is already in the normalised 0..1 domain.
        // Do not read the parameter back here: some hosts/parameter wrappers
        // may not expose the just-submitted value until their notification
        // cycle has completed. Keep the visual in lockstep with the gesture.
        currentValue = n;
        repaint();
        show(name + "  " + p.getCurrentValueAsText());
    }

    RP& p;
    Kind kind;
    juce::String name;
    Rectangle<float> src;
    float R, startN = 0.0f;
    float currentValue = 0.0f;
    bool isDragging = false;
    Show show;
    juce::ParameterAttachment att;
};

struct Pills : juce::Component
{
    Pills(RP& prm, std::vector<juce::String> l, std::vector<Rectangle<float>> r,
          Rectangle<float> sb, juce::String nm, Show s)
        : p(prm), labels(std::move(l)), rects(std::move(r)), src(sb), name(std::move(nm)),
          show(std::move(s)), att(prm, [this](float) { repaint(); })
    {
        att.sendInitialUpdate();
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }

    int cur() const { return juce::roundToInt(p.convertFrom0to1(p.getValue())); }

    void paint(Graphics& g) override
    {
        g.addTransform(juce::AffineTransform::scale(getWidth() / src.getWidth()));

        for (size_t i = 0; i < rects.size(); ++i)
            drawPill(g, rects[i].translated(-src.getX(), -src.getY()), labels[i], (int) i == cur());
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        const auto pt = e.position * (src.getWidth() / (float) getWidth());

        for (size_t i = 0; i < rects.size(); ++i)
            if (rects[i].translated(-src.getX(), -src.getY()).contains(pt))
            {
                att.setValueAsCompleteGesture((float) i);
                show(name + "  " + labels[i]);
            }
    }

private:
    RP& p;
    std::vector<juce::String> labels;
    std::vector<Rectangle<float>> rects;
    Rectangle<float> src;
    juce::String name;
    Show show;
    juce::ParameterAttachment att;
};

// ---------------------------------------------------------------- scene

void wood(Graphics& g, Rectangle<float> r, juce::Random& rnd)
{
    g.setGradientFill(juce::ColourGradient(Colour(0xff32190d), r.getX(), 0, Colour(0xff754322), r.getRight(), 0, false));
    g.fillRect(r);

    for (int i = 0; i < 70; ++i)
    {
        float x0 = r.getX() + rnd.nextFloat() * r.getWidth();
        g.setColour((rnd.nextBool() ? Colour(0xff170b05) : Colour(0xffb8793e))
                        .withAlpha(0.1f + rnd.nextFloat() * 0.18f));
        const float lw = 0.8f + rnd.nextFloat() * 1.4f;

        for (float y = r.getY(); y < r.getBottom(); y += 24)
        {
            const float x1 = x0 + (rnd.nextFloat() - 0.5f) * 2.6f;
            g.drawLine(x0, y, x1, y + 24, lw);
            x0 = x1;
        }
    }
}

void drawScene(Graphics& g)
{
    juce::Random rnd(1234);

    g.fillAll(Colour(0xff090705));
    wood(g, { 0, 0, 66, kH }, rnd);
    wood(g, { kW - 66, 0, 66, kH }, rnd);

    // faceplate
    const Rectangle<float> fp(60, 8, kW - 120, kH - 16);
    g.setGradientFill(juce::ColourGradient(Colour(0xff38271b), 0, 8, Colour(0xff17100b), 0, kH, false));
    g.fillRect(fp);

    for (int i = 0; i < 1100; ++i)
    {
        g.setColour((rnd.nextBool() ? juce::Colours::white : juce::Colours::black)
                        .withAlpha(0.02f + rnd.nextFloat() * 0.04f));
        g.fillRect(fp.getX() + rnd.nextFloat() * fp.getWidth(), fp.getY() + rnd.nextFloat() * fp.getHeight(),
                   20.0f + rnd.nextFloat() * 160.0f, 1.0f);
    }

    g.setColour(kCopper.withAlpha(0.78f));
    g.drawRect(fp.reduced(2.0f), 2.0f);
    g.setColour(juce::Colours::black.withAlpha(0.88f));
    g.drawRect(fp, 3.0f);
    g.setColour(Colour(0x44f0c28a));
    g.drawRect(fp.reduced(7.0f), 1.0f);

    // top bar — shrink until STATIC CHORD clears the preset arrows
    float titleSize = 56.0f;
    auto tf = fnt(titleSize, true, 0.9f, 0.12f);
    float w1 = textWidth(tf, "STATIC");
    float w2 = textWidth(tf, "CHORD");

    while (110.0f + w1 + 22.0f + w2 > 590.0f && titleSize > 40.0f)
    {
        titleSize -= 2.0f;
        tf = fnt(titleSize, true, 0.9f, 0.12f);
        w1 = textWidth(tf, "STATIC");
        w2 = textWidth(tf, "CHORD");
    }
    txt(g, "STATIC", { 114, 46, 400, 80 }, tf, juce::Colours::black.withAlpha(0.7f), juce::Justification::centredLeft);
    txt(g, "STATIC", { 110, 42, 400, 80 }, tf, kCream, juce::Justification::centredLeft);
    txt(g, "CHORD", { 110 + w1 + 22, 42, 400, 80 }, tf, kAmber, juce::Justification::centredLeft);
    g.setColour(Colour(0x55f4c27e));
    g.drawLine(112, 111, 555, 111, 1.0f);
    txt(g, u8("NOISE RESONATOR  \xC2\xB7  MODEL SC-1  \xC2\xB7  VST3"), { 112, 118, 500, 28 },
        fnt(17, true, 0.9f, 0.22f), kDim, juce::Justification::centredLeft);

    // preset window
    g.setColour(Colour(0xff0a0807));
    g.fillRoundedRectangle(kLcd.expanded(8), 10);
    g.setGradientFill(juce::ColourGradient(Colour(0xff4a260e), 0, kLcd.getY(), Colour(0xff160902), 0, kLcd.getBottom(), false));
    g.fillRoundedRectangle(kLcd, 7);
    g.setColour(kCopper.withAlpha(0.85f));
    g.drawRoundedRectangle(kLcd.reduced(2), 6, 1.8f);
    g.setColour(kAmber.withAlpha(0.22f));
    g.drawRoundedRectangle(kLcd.reduced(5), 5, 1.0f);

    for (bool left : { true, false })
    {
        const Rectangle<float> b(left ? 610.0f : 1032.0f, 78, 48, 52);
        g.setGradientFill(juce::ColourGradient(Colour(0xff4a463f), 0, b.getY(), Colour(0xff24211c), 0, b.getBottom(), false));
        g.fillRoundedRectangle(b, 8);
        g.setColour(Colour(0xff0d0b09));
        g.drawRoundedRectangle(b, 8, 1.6f);

        juce::Path ch;
        const float x = b.getX() + (left ? 30.0f : 18.0f), d = left ? -12.0f : 12.0f;
        ch.startNewSubPath(x, b.getY() + 14);
        ch.lineTo(x + d, b.getY() + 26);
        ch.lineTo(x, b.getY() + 38);
        g.setColour(kAmber.withAlpha(0.9f));
        g.strokePath(ch, juce::PathStrokeType(4.0f));
    }

    // VU meter: bezel and dial
    g.setColour(Colour(0xff0b0a08));
    g.fillRoundedRectangle(1197, 32, 258, 134, 9);
    g.setColour(Colour(0x40ffffff));
    g.drawRoundedRectangle(1198, 33, 256, 132, 9, 1.4f);

    g.saveState();
    g.reduceClipRegion(kDial.toNearestInt());
    // Backlit dial: warm paper lit by two lamps at the bottom corners,
    // darker toward the top and the sides.
    g.setGradientFill(juce::ColourGradient(Colour(0xfffff3c4), kPx, 150, Colour(0xffd9993a), kPx - 150, 40, true));
    g.fillRect(kDial);

    for (float lx : { 1244.0f, 1414.0f })
    {
        g.setGradientFill(juce::ColourGradient(Colour(0xaaffd98a), lx, 156, Colour(0x00ffb347), lx, 56, true));
        g.fillRect(kDial);
    }

    g.setGradientFill(juce::ColourGradient(Colour(0x00000000), 0, 92, Colour(0x66301800), 0, 46, false));
    g.fillRect(kDial);
    g.setGradientFill(juce::ColourGradient(Colour(0x66201000), 1214, 0, Colour(0x00201000), 1244, 0, false));
    g.fillRect(kDial);
    g.setGradientFill(juce::ColourGradient(Colour(0x66201000), 1442, 0, Colour(0x00201000), 1412, 0, false));
    g.fillRect(kDial);

    for (int db = -20; db <= 3; ++db)
    {
        const float a = juce::degreesToRadians(dbToAngle((float) db));
        const bool major = (db == -20 || db == -10 || db == -7 || db == -5 || db == -3 || db == 0 || db == 3);
        const float r2 = 98, r1 = r2 - (major ? 13.0f : 7.0f);
        g.setColour(db > 0 ? Colour(0xffa8281a) : Colour(0xff2b1a0a));
        g.drawLine(kPx + std::sin(a) * r1, kPy - std::cos(a) * r1, kPx + std::sin(a) * r2, kPy - std::cos(a) * r2, major ? 2.0f : 1.2f);
    }

    juce::Path zone;
    zone.addCentredArc(kPx, kPy, 90, 90, 0, juce::degreesToRadians(17.0f), juce::degreesToRadians(34.0f), true);
    g.setColour(Colour(0xffa8281a));
    g.strokePath(zone, juce::PathStrokeType(5.0f));

    static const char* vn[] = { "-20", "-10", "-7", "-5", "-3", "0", "+3" };
    static const float vd[] = { -20, -10, -7, -5, -3, 0, 3 };

    for (int i = 0; i < 7; ++i)
    {
        const float a = juce::degreesToRadians(dbToAngle(vd[i]));
        txt(g, vn[i], { kPx + std::sin(a) * 76 - 20, kPy - std::cos(a) * 76 - 10, 40, 20 },
            fnt(16, true, 0.85f, 0.0f), vd[i] > 0 ? Colour(0xffa8281a) : Colour(0xff2b1a0a));
    }

    txt(g, "VU", { kPx - 25, 112, 50, 28 }, fnt(22, true, 0.9f, 0.2f), Colour(0xff2b1a0a));
    g.setGradientFill(juce::ColourGradient(Colour(0x30ffffff), 0, 46, Colour(0x00ffffff), 0, 100, false));
    g.fillRect(kDial);
    g.restoreState();

    // status lamp socket — the live glow is painted over this from the output
    g.setColour(Colour(0xff140e0a));
    g.fillEllipse(1457, 66, 80, 80);
    g.setColour(Colour(0xff0c0907));
    g.fillEllipse(1483, 92, 28, 28);
    g.setColour(Colour(0xff3a2a1c));
    g.drawEllipse(1482, 91, 30, 30, 1.4f);

    // panels
    panel(g, { 70, 180, 427, 292 }, "SOURCE", rnd);
    panel(g, { 515, 180, 567, 292 }, "RESONATOR", rnd);
    panel(g, { 1100, 180, 422, 292 }, "INPUT FILTER", rnd);
    panel(g, { 60, 492, 538, 363 }, "ENVELOPES", rnd);
    panel(g, { 617, 492, 393, 363 }, "LFO", rnd);
    panel(g, { 1027, 490, 495, 365 }, u8("TAPE \xC2\xB7 OUTPUT"), rnd);

    // knobs: ticks, scale numbers, names
    for (const auto& k : kKnobs)
    {
        ticks(g, k.cx, k.cy, k.R);
        const auto sf = fnt(17, false, 0.85f, 0.0f);
        txt(g, k.lo, { k.cx - k.R * 1.15f, k.cy + k.R * 0.7f, 60, 22 }, sf, kDim);
        txt(g, k.hi, { k.cx + k.R * 0.55f, k.cy + k.R * 0.7f, 60, 22 }, sf, kDim);
        txt(g, k.name, { k.cx - 70, k.cy + k.R + 18, 140, 30 }, fnt(24, true, 0.88f, 0.1f), kCream);
    }

    // sliders
    for (const auto& s : kSlides)
    {
        const auto hb = s.slot.expanded(5);
        const float mx = hb.getCentreX();

        for (int i = -1; i <= 1; ++i)
        {
            g.setColour(kAmber.withAlpha(0.55f));
            g.drawLine(mx + (float) i * hb.getWidth() * 0.42f, hb.getY() - 6, mx + (float) i * hb.getWidth() * 0.46f, hb.getY() - 16, 2.0f);
        }

        const auto sf = fnt(17, false, 0.85f, 0.0f);
        txt(g, s.lo, { hb.getX() - 20, hb.getBottom() + 8, 50, 22 }, sf, kDim);
        txt(g, s.mid, { mx - 25, hb.getBottom() + 8, 50, 22 }, sf, kDim);
        txt(g, s.hi, { hb.getRight() - 30, hb.getBottom() + 8, 50, 22 }, sf, kDim);
        txt(g, s.name, { mx - 80, hb.getBottom() + 28, 160, 30 }, fnt(24, true, 0.88f, 0.1f), kCream);
    }

    for (float lx : { 879.0f, 1003.0f })
    {
        g.setGradientFill(juce::ColourGradient(Colour(0x66ffa83a), lx, 318, Colour(0x00ffa83a), lx, 336, true));
        g.fillEllipse(lx - 18, 300, 36, 36);
        g.setGradientFill(juce::ColourGradient(Colour(0xffffd58a), lx - 2, 316, Colour(0xffa8581a), lx + 6, 326, true));
        g.fillEllipse(lx - 7, 311, 14, 14);
    }

    // faders
    txt(g, "AMP", { 164, 530, 100, 26 }, fnt(22, true, 0.88f, 0.15f), kCream);
    txt(g, "FILTER", { 413, 530, 100, 26 }, fnt(22, true, 0.88f, 0.15f), kCream);

    for (const auto& f : kFades)
    {
        g.setColour(kAmber.withAlpha(0.25f));

        for (float y = 600; y < 810; y += 50)
        {
            g.drawLine(f.x - 22, y, f.x - 12, y, 1.2f);
            g.drawLine(f.x + 12, y, f.x + 22, y, 1.2f);
        }

        txt(g, f.letter, { f.x - 20, 818, 40, 28 }, fnt(22, true, 0.9f, 0.0f), kCream);
    }

    // LFO display, tape / output divider
    g.setColour(Colour(0xff0a0807));
    g.fillRoundedRectangle(kLcd2.expanded(5), 8);
    g.setGradientFill(juce::ColourGradient(Colour(0xff4a260e), 0, kLcd2.getY(), Colour(0xff160902), 0, kLcd2.getBottom(), false));
    g.fillRoundedRectangle(kLcd2, 6);
    g.setColour(kAmber.withAlpha(0.2f));
    g.drawRoundedRectangle(kLcd2.reduced(2), 5, 2.0f);

    g.setColour(Colour(0xff4d483c));
    g.drawLine(1050, 693, 1500, 693, 1.6f);

    // bottom bar
    const Rectangle<float> bb(60, 872, kW - 120, 98);
    g.setGradientFill(juce::ColourGradient(Colour(0xff49301e), 0, bb.getY(), Colour(0xff1b120b), 0, bb.getBottom(), false));
    g.fillRoundedRectangle(bb, 8);
    g.setColour(kCopper.withAlpha(0.72f));
    g.drawRoundedRectangle(bb, 8, 1.5f);
    g.setColour(juce::Colours::black.withAlpha(0.78f));
    g.drawRoundedRectangle(bb.reduced(3.0f), 6, 1.0f);

    for (float fx : { 0.0f, 1.0f })
        for (float fy : { 0.0f, 1.0f })
            screw(g, bb.getX() + 18 + fx * (bb.getWidth() - 36), bb.getY() + 18 + fy * (bb.getHeight() - 36), 7, rnd.nextFloat() * 3);

    txt(g, "Static Chord", { 120, 890, 340, 62 }, fnt(52, false, 0.95f, 0.02f, true), Colour(0xffa97a3d), juce::Justification::centredLeft);
    txt(g, "ANALOG RESONATOR SYNTHESIZER", { 520, 905, 640, 34 }, fnt(19, true, 0.9f, 0.35f), kDim);

    g.setGradientFill(juce::ColourGradient(Colour(0xffb08a4a), 0, 899, Colour(0xff6d5226), 0, 943, false));
    g.fillRoundedRectangle(1380, 899, 104, 44, 6);
    g.setColour(Colour(0xff2a1f10));
    g.drawRoundedRectangle(1380, 899, 104, 44, 6, 1.4f);
    txt(g, "v" + juce::String(ProjectInfo::versionString), { 1380, 899, 104, 44 }, fnt(22, true, 0.9f, 0.1f), Colour(0xff2a1f10));

    g.setColour(Colour(0xff0a0807));
    g.fillRoundedRectangle(1130, 888, 230, 72, 14);


    // vignette
    g.setGradientFill(juce::ColourGradient(juce::Colours::transparentBlack, kW * 0.5f, kH * 0.5f,
                                           juce::Colours::black.withAlpha(0.5f), 0, 0, true));
    g.fillRect(fp);
}

// ---------------------------------------------------------------- editor

struct Step : juce::Component
{
    Step(RP& prm, int dir, Show s)
        : p(prm), direction(dir), show(std::move(s)), att(prm, [](float) {})
    {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }

    void mouseDown(const juce::MouseEvent&) override
    {
        static const char* names[] = { "BERLIN DEEP", "HOLLOW", "METAL", "WIDE", "DUB", "CUSTOM" };

        int i = juce::roundToInt(p.convertFrom0to1(p.getValue()));
        i = (i + direction + 6) % 6;

        att.setValueAsCompleteGesture(static_cast<float>(i));
        show(juce::String::formatted("%02d - ", i + 1) + names[i]);
    }

    RP& p;
    int direction;
    Show show;
    juce::ParameterAttachment att;
};

struct Toggle : juce::Component
{
    Toggle(RP& prm, juce::String label, Rectangle<float> sb, Show s)
        : p(prm), name(std::move(label)), src(sb), show(std::move(s)),
          att(prm, [this](float) { repaint(); })
    {
        att.sendInitialUpdate();
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }

    void paint(Graphics& g) override
    {
        g.addTransform(juce::AffineTransform::scale(getWidth() / juce::jmax(1.0f, src.getWidth())));

        const bool on = p.getValue() >= 0.5f;
        drawPill(g, { 0.0f, 0.0f, src.getWidth(), src.getHeight() }, name, on);
    }

    void mouseDown(const juce::MouseEvent&) override
    {
        const bool on = p.getValue() >= 0.5f;
        att.setValueAsCompleteGesture(on ? 0.0f : 1.0f);
        show(name + (on ? "  OFF" : "  ON"));
    }

    RP& p;
    juce::String name;
    Rectangle<float> src;
    Show show;
    juce::ParameterAttachment att;
};
} // namespace

// ---------------------------------------------------------------- editor

struct DubNoiseAudioProcessorEditor::Impl
{
    juce::OwnedArray<juce::Component> kids;
    std::vector<Rectangle<float>> kidSrc;
    juce::Image bg;
    float bgScale = 0.0f;
    juce::String lcd, lcd2;
    int hold = 0;
    float vu = 0.0f;
};

DubNoiseAudioProcessorEditor::DubNoiseAudioProcessorEditor(DubNoiseAudioProcessor& p)
    : AudioProcessorEditor(&p), impl(std::make_unique<Impl>()), proc(p)
{
    setSize(1100, 684);
    setResizeLimits(795, 495, 1590, 989);
    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio((double) (kW / kH));

    auto& ap = proc.parameters;
    impl->lcd = idleText(ap);
    impl->lcd2 = lfoText(ap);

    const Show show = [this](const juce::String& s)
    {
        impl->lcd = s.toUpperCase();
        impl->hold = 45;
        repaint();
    };

    auto addKid = [this](juce::Component* c, Rectangle<float> sb)
    {
        impl->kids.add(c);
        impl->kidSrc.push_back(sb);
        addAndMakeVisible(c);
    };

    for (const auto& k : kKnobs)
        if (auto* pr = ap.getParameter(k.id))
        {
            const Rectangle<float> sb(k.cx - k.R * 1.25f, k.cy - k.R * 1.25f, k.R * 2.5f, k.R * 2.5f);
            addKid(new Ctl(*pr, Ctl::Knob, k.name, sb, k.R, show), sb);
        }

    for (const auto& s : kSlides)
        if (auto* pr = ap.getParameter(s.id))
        {
            const auto sb = s.slot.expanded(5);
            addKid(new Ctl(*pr, Ctl::HSlide, s.name, sb, 0, show), sb);
        }

    for (const auto& f : kFades)
        if (auto* pr = ap.getParameter(f.id))
        {
            const Rectangle<float> sb(f.x - 24, 566, 48, 246);
            addKid(new Ctl(*pr, Ctl::VFade, juce::String(f.id).toUpperCase(), sb, 0, show), sb);
        }

    for (const auto& d : pillDefs())
        if (auto* pr = ap.getParameter(d.id))
        {
            auto sb = d.rects.front();

            for (const auto& r : d.rects)
                sb = sb.getUnion(r);

            sb = sb.expanded(8);
            addKid(new Pills(*pr, d.labels, d.rects, sb, d.name, show), sb);
        }

    if (auto* pr = ap.getParameter("voicing"))
    {
        addKid(new Step(*pr, -1, show), { 610.0f, 78.0f, 48.0f, 52.0f });
        addKid(new Step(*pr, 1, show), { 1032.0f, 78.0f, 48.0f, 52.0f });
    }

    if (auto* pr = ap.getParameter("filterOn"))
        addKid(new Toggle(*pr, "FILTER", { 1144.0f, 902.0f, 100.0f, 44.0f }, show),
               { 1144.0f, 902.0f, 100.0f, 44.0f });

    if (auto* pr = ap.getParameter("lfoSync"))
        addKid(new Toggle(*pr, "SYNC", { 1256.0f, 902.0f, 88.0f, 44.0f }, show),
               { 1256.0f, 902.0f, 88.0f, 44.0f });

    startTimerHz(30);

    // The editor was sized before its child controls were created.
    // Lay out all children now, once their components exist.
    resized();
    repaint();
}

DubNoiseAudioProcessorEditor::~DubNoiseAudioProcessorEditor() = default;

void DubNoiseAudioProcessorEditor::resized()
{
    const float s = (float) getWidth() / kW;

    for (int i = 0; i < impl->kids.size(); ++i)
        impl->kids[i]->setBounds((impl->kidSrc[(size_t) i] * s).getSmallestIntegerContainer());

    impl->bgScale = 0.0f;
}

void DubNoiseAudioProcessorEditor::paint(Graphics& g)
{
    const float s = (float) getWidth() / kW;
    const float ds = juce::jmax(1.0f, getDesktopScaleFactor());

    if (impl->bg.isNull() || std::abs(impl->bgScale - s * ds) > 1.0e-4f)
    {
        impl->bgScale = s * ds;
        impl->bg = juce::Image(juce::Image::ARGB, juce::roundToInt((float) getWidth() * ds),
                               juce::roundToInt((float) getHeight() * ds), true);
        Graphics gi(impl->bg);
        gi.addTransform(juce::AffineTransform::scale(s * ds));
        drawScene(gi);
    }

    g.setImageResamplingQuality(Graphics::highResamplingQuality);
    g.drawImage(impl->bg, getLocalBounds().toFloat());

    g.addTransform(juce::AffineTransform::scale(s));

    glowTxt(g, impl->lcd, kLcd, fnt(36, true, 0.88f, 0.12f), Colour(0xffffa238));
    glowTxt(g, impl->lcd2, kLcd2, fnt(24, true, 0.88f, 0.1f), Colour(0xffffa238));
    // The lamps behind the dial brighten a little with the signal.
    {
        const float lit = juce::jlimit(0.0f, 1.0f, impl->vu * 4.0f);

        g.saveState();
        g.reduceClipRegion(kDial.toNearestInt());

        for (float lx : { 1244.0f, 1414.0f })
        {
            g.setGradientFill(juce::ColourGradient(
                Colour(0xffffc860).withAlpha(0.10f + 0.22f * lit), lx, 156.0f,
                Colour(0x00ffb040), lx, 66.0f, true));
            g.fillRect(kDial);
        }

        g.restoreState();
    }
    // VU needle (0 VU = -14 dBFS)
    const float db = 20.0f * std::log10(juce::jmax(impl->vu, 1.0e-5f)) + 14.0f;
    const float a = juce::degreesToRadians(dbToAngle(db));

    g.saveState();
    g.reduceClipRegion(kDial.toNearestInt());
    g.setColour(juce::Colours::black.withAlpha(0.3f));
    g.drawLine(kPx + 2, kPy + 2, kPx + std::sin(a) * 104 + 2, kPy - std::cos(a) * 104 + 2, 3.0f);
    g.setColour(Colour(0xffc4301d));
    g.drawLine(kPx, kPy, kPx + std::sin(a) * 104, kPy - std::cos(a) * 104, 2.8f);
    g.setColour(Colour(0xff1a1612));
    g.fillEllipse(kPx - 20, kPy - 20, 40, 40);
    g.restoreState();

    const float glow = juce::jlimit(0.16f, 1.0f, impl->vu * 3.2f);
    g.setColour(Colour(0xffffa83a).withAlpha(0.45f * glow));
    g.fillEllipse(1457.0f, 66.0f, 80.0f, 80.0f);
    g.setGradientFill(juce::ColourGradient(Colour(0xffffd58a).withAlpha(glow), 1493.0f, 101.0f,
                                           Colour(0xff8a3d08).withAlpha(glow), 1507.0f, 118.0f, true));
    g.fillEllipse(1483.0f, 92.0f, 28.0f, 28.0f);
}

void DubNoiseAudioProcessorEditor::timerCallback()
{
    const float lvl = proc.outLevel.exchange(0.0f);
    const float previous = impl->vu;
    impl->vu += (lvl - impl->vu) * (lvl > impl->vu ? 0.55f : 0.10f);

    const bool vuMoved = std::abs(impl->vu - previous) > 0.0008f;

    bool lcdChanged = false;

    if (impl->hold > 0)
    {
        if (--impl->hold == 0)
        {
            impl->lcd = idleText(proc.parameters);
            lcdChanged = true;
        }
    }
    else
    {
        const auto idle = idleText(proc.parameters);
        if (idle != impl->lcd)
        {
            impl->lcd = idle;
            lcdChanged = true;
        }
    }

    const auto nextLfo = lfoText(proc.parameters);
    const bool lfoChanged = nextLfo != impl->lcd2;
    impl->lcd2 = nextLfo;

    if (vuMoved || lfoChanged || lcdChanged || impl->hold > 0)
        repaint();
}
