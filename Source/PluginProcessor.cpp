#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

KDProcessor::KDProcessor()
    : juce::AudioProcessor (BusesProperties()
          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)) {}

void KDProcessor::clearState()
{
    pos = 0; haveChroma = false;
    std::fill (std::begin (chroma), std::end (chroma), 0.f);
    key = -1; conf = 0.f;
}

static float pearson (const float* x, const float* y)
{
    float mx = 0, my = 0;
    for (int i = 0; i < 12; ++i) { mx += x[i]; my += y[i]; }
    mx /= 12; my /= 12;
    float sxy = 0, sxx = 0, syy = 0;
    for (int i = 0; i < 12; ++i)
    {
        float a = x[i] - mx, b = y[i] - my;
        sxy += a * b; sxx += a * a; syy += b * b;
    }
    return (sxx > 0 && syy > 0) ? sxy / std::sqrt (sxx * syy) : 0.f;
}

void KDProcessor::analyse()
{
    double e = 0;
    for (float v : fifo) e += (double) v * v;
    const bool loud = std::sqrt (e / N) > 0.003;
    signal = loud;
    if (! loud) return;

    std::copy (fifo.begin(), fifo.end(), work.begin());
    std::fill (work.begin() + N, work.end(), 0.f);
    win.multiplyWithWindowingTable (work.data(), (size_t) N);
    fft.performFrequencyOnlyForwardTransform (work.data());

    float c[12] {};
    for (int k = 1; k < N / 2; ++k)
    {
        const double f = k * sampleRate / N;
        if (f < 65.0 || f > 2100.0) continue;
        int pc = ((int) std::lround (12.0 * std::log2 (f / 440.0)) % 12 + 12 + 9) % 12;
        c[pc] += work[(size_t) k];
    }
    float sum = 0; for (float v : c) sum += v;
    if (sum <= 0) return;
    for (int i = 0; i < 12; ++i)
    {
        c[i] /= sum;
        chroma[i] = haveChroma ? chroma[i] * 0.88f + c[i] * 0.12f : c[i];
    }
    haveChroma = true;

    static const float maj[12] = {6.35f,2.23f,3.48f,2.33f,4.38f,4.09f,2.52f,5.19f,2.39f,3.66f,2.29f,2.88f};
    static const float mnr[12] = {6.33f,2.68f,3.52f,5.38f,2.60f,3.53f,2.54f,4.75f,3.98f,2.69f,3.34f,3.17f};
    float best = -2.f; int bestKey = -1;
    for (int m = 0; m < 2; ++m)
        for (int t = 0; t < 12; ++t)
        {
            float prof[12];
            for (int i = 0; i < 12; ++i) prof[i] = (m ? mnr : maj)[(i - t + 12) % 12];
            const float r = pearson (chroma, prof);
            if (r > best) { best = r; bestKey = t + 12 * m; }
        }
    key = bestKey;
    conf = juce::jlimit (0.f, 1.f, best);
}

void KDProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    if (resetReq.exchange (false)) clearState();

    const int n = b.getNumSamples(), ch = b.getNumChannels();
    if (ch == 0 || n == 0) return;
    level = b.getMagnitude (0, n);

    for (int i = 0; i < n; ++i)
    {
        float s = 0;
        for (int c = 0; c < ch; ++c) s += b.getReadPointer (c)[i];
        fifo[(size_t) pos++] = s / (float) ch;
        if (pos == N) { pos = 0; if (! locked) analyse(); }
    }
    // audio passes through unchanged
}

juce::AudioProcessorEditor* KDProcessor::createEditor() { return new KDEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new KDProcessor(); }
