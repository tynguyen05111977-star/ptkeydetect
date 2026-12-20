#pragma once
#include "PluginProcessor.h"

static juce::String U8 (const char* s) { return juce::String::fromUTF8 (s); }
static juce::Font F (float h, bool bold = false)
{
    return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
}
static float textW (const juce::Font& f, const juce::String& s)
{
    juce::GlyphArrangement ga; ga.addLineOfText (f, s, 0, 0);
    return ga.getBoundingBox (0, -1, true).getWidth();
}

class KDEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit KDEditor (KDProcessor& pr) : juce::AudioProcessorEditor (&pr), p (pr)
    {
        setSize (681, 590);
        for (auto* b : { &redo, &send, &alt })
        {
            addAndMakeVisible (*b);
            b->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff18244a));
            b->setColour (juce::TextButton::textColourOffId, juce::Colours::white);
        }
        send.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2f6df0));
        redo.setButtonText (U8 ("Dò lại"));
        send.setButtonText (U8 ("Gửi Auto-Tune"));
        addAndMakeVisible (autoSend); addAndMakeVisible (lockB);
        autoSend.setButtonText (U8 ("Tự động gửi"));
        lockB.setButtonText (U8 ("Khóa tông"));
        for (auto* t : { &autoSend, &lockB })
        {
            t->setColour (juce::ToggleButton::textColourId, juce::Colours::white);
            t->setColour (juce::ToggleButton::tickColourId, juce::Colour (0xff3b82f6));
        }
        autoSend.setToggleState (true, juce::dontSendNotification);

        redo.onClick = [this] { p.resetDetection(); ov = -1; lastKey = -2; say (U8 ("Đang dò lại…")); };
        send.onClick = [this] { sendKey(); };
        alt.onClick  = [this] { int d = display(); if (d >= 0) ov = relative (d); };
        lockB.onClick = [this] { p.locked = lockB.getToggleState(); redo.setEnabled (! p.locked); };
        startTimerHz (30);
    }

    void resized() override
    {
        const int W = getWidth();
        alt.setBounds (W / 2 - 60, 252, 120, 32);
        lockB.setBounds (22, 430, 110, 36);
        redo.setBounds (150, 430, 100, 36);
        send.setBounds (262, 430, 170, 36);
        autoSend.setBounds (470, 430, 150, 36);
    }

    void paint (juce::Graphics& g) override
    {
        const int W = getWidth(), H = getHeight();
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff131c3b), W / 2.f, 220.f,
                                                 juce::Colour (0xff0a0e1c), W / 2.f, (float) H, true));
        g.fillAll();

        // header
        g.setColour (juce::Colour (0xffe23b4e)); g.fillEllipse (20, 16, 26, 26);
        g.setColour (juce::Colours::white);
        g.setFont (F (17, true)); g.drawText ("pt.KeyDetect", 54, 14, 200, 30, juce::Justification::left);
        // tabs
        const char* tabs[3] = { "Trực tiếp", "Từ file", "Thủ công" };
        for (int i = 0; i < 3; ++i)
        {
            juce::Rectangle<float> r (W / 2.f - 150 + i * 100.f, 62, 96, 32);
            if (i == 0) { g.setColour (juce::Colour (0xff18244a)); g.fillRoundedRectangle (r, 9); }
            g.setColour (i == 0 ? juce::Colours::white : juce::Colour (0xff7d88ad));
            g.setFont (F (13, true)); g.drawText (U8 (tabs[i]), r.toNearestInt(), juce::Justification::centred);
        }

        const int dk = display();
        const bool sig = p.signal, sure = p.conf >= 0.6f;
        juce::Colour ring = dk < 0 || ! sig ? juce::Colour (0xff4a5580)
                          : sure ? juce::Colour (0xff37e08a) : juce::Colour (0xfff5b84a);

        // ring
        const float cx = W / 2.f, cy = 225.f, r = 118.f;
        for (int i = 4; i >= 1; --i)
        {
            g.setColour (ring.withAlpha (0.07f));
            g.drawEllipse (cx - r - i * 3, cy - r - i * 3, (r + i * 3) * 2, (r + i * 3) * 2, 7.f);
        }
        g.setColour (ring); g.drawEllipse (cx - r, cy - r, r * 2, r * 2, 7.f);

        // key text
        if (dk >= 0)
        {
            const int t = dk % 12; const bool mn = dk >= 12;
            juce::Font fb = F (38, true), fl = F (38);
            const juce::String a (kNames[t]), b (mn ? "Minor" : "Major");
            const float wa = textW (fb, a), wb = textW (fl, b), x0 = cx - (wa + 10 + wb) / 2;
            g.setColour (juce::Colours::white);
            g.setFont (fb); g.drawText (a, (int) x0, 160, (int) wa + 4, 50, juce::Justification::left);
            g.setColour (juce::Colour (0xffc9d2ee));
            g.setFont (fl); g.drawText (b, (int) (x0 + wa + 10), 160, (int) wb + 6, 50, juce::Justification::left);
            g.setFont (F (12, true));
            g.drawText (U8 (kVN[t]) + U8 (mn ? " THỨ" : " TRƯỞNG"), (int) cx - 110, 218, 220, 20, juce::Justification::centred);
            alt.setButtonText ("<> " + juce::String (kNames[(relative (dk)) % 12]) + (mn ? " Major" : " Minor"));
            alt.setVisible (true);
        }
        else
        {
            g.setColour (juce::Colour (0xff7d88ad)); g.setFont (F (20, true));
            g.drawText (U8 ("Chờ tín hiệu…"), (int) cx - 110, 175, 220, 40, juce::Justification::centred);
            alt.setVisible (false);
        }
        g.setColour (juce::Colour (0xff7d88ad)); g.setFont (F (10, true));
        g.drawText (U8 ("NHẬN DIỆN"), (int) cx - 60, 296, 120, 14, juce::Justification::centred);

        // left card: confidence
        card (g, { 16, 150, 150, 100 }, juce::Colour (0xff1f2a4d));
        g.setColour (juce::Colour (0xff7d88ad)); g.setFont (F (10, true));
        g.drawText (U8 ("ĐỘ TIN CẬY"), 16, 160, 150, 14, juce::Justification::centred);
        g.setColour (juce::Colours::white); g.setFont (F (30, true));
        g.drawText (dk >= 0 ? juce::String (juce::roundToInt (p.conf * 100.f)) + "%" : "--", 16, 180, 150, 40, juce::Justification::centred);
        g.setColour (juce::Colour (0xff7d88ad)); g.setFont (F (11));
        g.drawText (U8 ("Krumhansl-Schmuckler"), 16, 224, 150, 16, juce::Justification::centred);

        // right card: status
        card (g, { (float) W - 166, 150, 150, 100 }, ring);
        g.setColour (juce::Colour (0xff7d88ad)); g.setFont (F (10, true));
        g.drawText (U8 ("NHẬN DIỆN ÂM THANH"), W - 166, 168, 150, 14, juce::Justification::centred);
        g.setColour (ring); g.setFont (F (13, true));
        g.drawText (dk < 0 ? U8 ("Chưa có tín hiệu") : sure ? U8 ("✓ Đã xác nhận") : U8 ("Đang phân tích"),
                    W - 166, 196, 150, 20, juce::Justification::centred);

        // level dots
        const int lit = juce::jmin (24, (int) (std::sqrt (lvl) * 30.f));
        for (int i = 0; i < 24; ++i)
        {
            auto col = juce::Colour::fromHSL (std::fmod (190.f + i * 6.f + (i > 13 ? 40.f : 0.f), 360.f) / 360.f,
                                              0.7f, i < 4 ? 0.28f : 0.55f, 1.f);
            if (i > 17) col = juce::Colour::fromHSL ((350.f - (i - 18) * 4.f) / 360.f, 0.6f, 0.3f, 1.f);
            g.setColour (col.withAlpha (i < lit ? 1.f : 0.3f));
            g.fillEllipse (cx - 24 * 7.f + i * 14.f, 358, 9, 9);
        }
        // status pill
        g.setColour (ring); g.setFont (F (11, true));
        g.drawText (dk < 0 ? U8 ("CHỜ TÍN HIỆU") : sure ? U8 ("ĐÃ XÁC NHẬN") : U8 ("ĐANG PHÂN TÍCH"),
                    (int) cx - 90, 386, 180, 18, juce::Justification::centred);
        if (toastTicks > 0)
        {
            g.setColour (juce::Colour (0xff18244a)); g.fillRoundedRectangle (cx - 140, 402, 280, 22, 8);
            g.setColour (juce::Colours::white); g.setFont (F (12));
            g.drawText (toast, (int) cx - 140, 402, 280, 22, juce::Justification::centred);
        }

        // piano
        const int y0 = 478, h = 88; const float kw = W / 14.f;
        const int w7[7] = { 0, 2, 4, 5, 7, 9, 11 };
        bool hi[12] {};
        if (dk >= 0) { const int t = dk % 12; hi[t] = hi[(t + (dk >= 12 ? 3 : 4)) % 12] = hi[(t + 7) % 12] = true; }
        for (int i = 0; i < 14; ++i)
        {
            const int s = (i > 6 ? 12 : 0) + w7[i % 7];
            g.setColour (hi[s % 12] ? juce::Colour (0xff3b78f0) : juce::Colour (0xff141e44));
            g.fillRect (i * kw, (float) y0, kw - 1, (float) h);
            if (i % 7 == 0) { g.setColour (juce::Colour (0xff6c78a6)); g.setFont (F (10));
                g.drawText ("C" + juce::String (3 + i / 7), (int) (i * kw) + 4, y0 + h - 16, 30, 14, juce::Justification::left); }
        }
        const int bw[10] = { 0, 1, 3, 4, 5, 7, 8, 10, 11, 12 }, bs[10] = { 1, 3, 6, 8, 10, 13, 15, 18, 20, 22 };
        for (int i = 0; i < 10; ++i)
        {
            g.setColour (hi[bs[i] % 12] ? juce::Colour (0xff5b95ff) : juce::Colour (0xff0b1130));
            g.fillRoundedRectangle ((bw[i] + 1) * kw - kw * 0.3f, (float) y0, kw * 0.6f, h * 0.6f, 3.f);
        }
        g.setColour (juce::Colour (0xff0a0f22)); g.fillRect (0, y0 + h, W, H - y0 - h);
        g.setColour (juce::Colour (0xffaab3d4)); g.setFont (F (11));
        g.drawText ("pt.KeyDetect Lite  v1.0", 14, y0 + h, 300, H - y0 - h, juce::Justification::left);
    }

private:
    KDProcessor& p;
    juce::TextButton redo, send, alt;
    juce::ToggleButton autoSend, lockB;
    int lastKey = -2, ov = -1, toastTicks = 0;
    float lvl = 0.f;
    juce::String toast;

    static int relative (int k) { const int t = k % 12; return k >= 12 ? (t + 3) % 12 : (t + 9) % 12 + 12; }
    int display() const { return ov >= 0 ? ov : p.key.load(); }
    void say (const juce::String& s) { toast = s; toastTicks = 60; }
    static void card (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
    {
        g.setColour (juce::Colour (0xff0d1430)); g.fillRoundedRectangle (r, 12);
        g.setColour (c); g.drawRoundedRectangle (r, 12, 1.5f);
    }
    void sendKey()
    {
        const int d = display(); if (d < 0) return;
        const juce::String txt = juce::String (kNames[d % 12]) + (d >= 12 ? " Minor" : " Major");
        juce::SystemClipboard::copyTextToClipboard (txt);
        say (U8 ("Đã sao chép: ") + txt);
    }
    void timerCallback() override
    {
        lvl = lvl * 0.7f + p.level.load() * 0.3f;
        const int k = p.key.load();
        if (k != lastKey)
        {
            lastKey = k; ov = -1;
            if (k >= 0 && autoSend.getToggleState()) sendKey();
        }
        if (toastTicks > 0) --toastTicks;
        repaint();
    }
};
