#pragma once
#include <juce_dsp/juce_dsp.h>
#include "Parameters.h"

namespace lv
{
// Línea de retardo circular con lectura interpolada. Solo reserva memoria en prepare().
struct Line
{
    std::vector<float> buf; int w = 0;
    void prepare (int n) { buf.assign ((size_t) juce::jmax (4, n), 0.0f); w = 0; }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); }
    void push (float x) { buf[(size_t) w] = x; if (++w >= (int) buf.size()) w = 0; }
    float read (float d) const
    {
        const int n = (int) buf.size();
        d = juce::jlimit (1.0f, (float) (n - 2), d);
        float p = (float) w - d; if (p < 0) p += (float) n;
        int i = (int) p; const float f = p - (float) i; if (i >= n) i = 0;
        return buf[(size_t) i] + f * (buf[(size_t) ((i + 1) % n)] - buf[(size_t) i]);
    }
};

// Reverb FDN de 8 líneas: el Decay en segundos corresponde al RT60.
struct Reverb
{
    Line line[8]; float len[8] {}, gain[8] {}, lp[8] {}; double sr = 44100;
    void prepare (double s)
    {
        sr = s;
        const float ms[8] { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.1f, 73.9f };
        for (int i = 0; i < 8; ++i) { len[i] = (float) (ms[i] * 0.001 * s); line[i].prepare ((int) len[i] + 8); lp[i] = 0; }
        setDecay (1.4f);
    }
    void setDecay (float t60) { for (int i = 0; i < 8; ++i) gain[i] = (float) std::pow (10.0, -3.0 * len[i] / (sr * t60)); }
    void clear() { for (int i = 0; i < 8; ++i) { line[i].clear(); lp[i] = 0; } }
    void process (float inL, float inR, float& outL, float& outR)
    {
        float y[8], sum = 0;
        for (int i = 0; i < 8; ++i)
        {
            y[i] = line[i].read (len[i]);
            lp[i] += 0.6f * (y[i] - lp[i]);
            sum += lp[i];
        }
        for (int i = 0; i < 8; ++i)
            line[i].push ((i & 1 ? inR : inL) + gain[i] * (lp[i] - 0.25f * sum));
        outL = 0.35f * (y[0] - y[2] + y[4] - y[6]);
        outR = 0.35f * (y[1] - y[3] + y[5] - y[7]);
    }
};

// Seguidor de envolvente
struct Follower
{
    float env = 0, a = 0, r = 0;
    void set (double sr, float atkMs, float relMs)
    {
        a = (float) std::exp (-1000.0 / (sr * atkMs));
        r = (float) std::exp (-1000.0 / (sr * relMs));
    }
    float operator() (float x)
    {
        x = std::abs (x);
        env = x + (x > env ? a : r) * (env - x);
        return env;
    }
};

class Engine
{
public:
    void prepare (double s, int)
    {
        sr = s;
        for (auto& ch : filters) for (auto& f : ch) { f.coefficients = new juce::dsp::IIR::Coefficients<float> (1, 0, 0, 1, 0, 0); f.reset(); }
        for (auto& l : echo)   l.prepare ((int) (sr * 2.5));
        for (auto& l : mod)    l.prepare ((int) (sr * 0.06));
        for (auto& l : dbl)    l.prepare ((int) (sr * 0.06));
        for (auto& l : burst)  l.prepare ((int) (sr * 2.0));
        for (auto& l : demon)  l.prepare ((int) (sr * 0.1));
        reverb.prepare (sr);
        duckEnv.set (sr, 5, 250);
        essEnv.set (sr, 1, 60);
        essL = essR = 0;
        lfo = grain = beat = 0;
        first = true;
    }

    // Procesa en sitio. bpm y ppq vienen del DAW.
    void process (float* L, float* R, int n, const Values& p, double bpm, double ppq, bool playing)
    {
        const auto v = [] (const std::atomic<float>* a) { return a->load (std::memory_order_relaxed); };
        const auto on = [&] (const std::atomic<float>* a) { return v (a) > 0.5f; };

        updateFilters (p);
        const bool vocal = on (p.vocalOn), amb = on (p.ambOn);
        const float amt = vocal ? v (p.amount) * 0.01f : 0.0f;

        comp.set (sr, v (p.compAtk), v (p.compRel));
        reverb.setDecay (v (p.revDecay));

        const float thr = v (p.compThr), slope = 1.0f - 1.0f / v (p.compRatio);
        const float makeup = on (p.compOn) ? v (p.compGain) : 0.0f;
        const float drive = on (p.satOn) ? v (p.satDrive) * 0.01f : 0.0f;
        const float deess = v (p.deess) * 0.01f;
        const float essCoef = 1.0f - (float) std::exp (-juce::MathConstants<double>::twoPi * 5500.0 / sr);

        const float rev = amb && on (p.revOn) ? v (p.revAmt) * 0.01f : 0.0f;
        const float dly = amb && on (p.dlyOn) ? v (p.dlyAmt) * 0.01f : 0.0f;
        const float fb = v (p.dlyFb) * 0.01f;
        const float duckDepth[] { 0.0f, 0.35f, 0.65f, 0.92f };
        const float duck = duckDepth[juce::jlimit (0, 3, (int) v (p.duck))];
        const double divs[] { 1.0, 0.75, 0.5, 0.25 };
        if (bpm < 30 || bpm > 300) bpm = 120;
        const double beatSecs = 60.0 / bpm;
        const float echoLen = (float) (sr * beatSecs * divs[juce::jlimit (0, 3, (int) v (p.dlyDiv))]);

        const bool vx = on (p.vxOn), rf = on (p.rfOn), ts = on (p.tsOn), dm = on (p.dmOn);
        const float vxI = v (p.vxInt) * 0.01f, vxM = vx ? v (p.vxMix) * 0.01f : 0.0f;
        const float rfI = v (p.rfInt) * 0.01f, rfM = rf ? v (p.rfMix) * 0.01f : 0.0f;
        const float tsI = v (p.tsInt) * 0.01f, tsM = ts ? v (p.tsMix) * 0.01f : 0.0f;
        const float dmI = v (p.dmInt) * 0.01f, dmM = dm ? v (p.dmMix) * 0.01f : 0.0f;
        // Demon: de -3 a -12 semitonos
        const float ratio = std::pow (2.0f, -(3.0f + 9.0f * dmI) / 12.0f);
        const float window = (float) (sr * 0.045);
        const double burstLen = sr * beatSecs * 0.25;      // semicorchea

        if (playing) beat = ppq;

        const float inG  = juce::Decibels::decibelsToGain (v (p.inGain));
        const float outG = juce::Decibels::decibelsToGain (v (p.outGain));
        const float wetT = on (p.power) && ! on (p.bypass) ? 1.0f : 0.0f;
        const float mixT = v (p.mix) * 0.01f;
        if (first) { sIn = inG; sOut = outG; sWet = wetT; sMix = mixT; sEcho = echoLen; first = false; }
        const float k = 1.0f - (float) std::exp (-1.0 / (sr * 0.01));

        for (int i = 0; i < n; ++i)
        {
            sIn += k * (inG - sIn); sOut += k * (outG - sOut);
            sWet += k * (wetT - sWet); sMix += k * (mixT - sMix);
            sEcho += 0.0005f * (echoLen - sEcho);

            const float dryL = L[i], dryR = R[i];
            float x[2] { dryL * sIn, dryR * sIn };

            // --- cadena vocal (la perilla principal la mezcla en paralelo) ---
            float y[2] { x[0], x[1] };
            for (int c = 0; c < 2; ++c)
            {
                for (int f = 0; f < numFilters; ++f) y[c] = filters[c][f].processSample (y[c]);
                float& low = c == 0 ? essL : essR;
                low += essCoef * (y[c] - low);
            }
            // de-esser de banda dividida
            const float hiL = y[0] - essL, hiR = y[1] - essR;
            const float ess = essEnv (juce::jmax (std::abs (hiL), std::abs (hiR)));
            const float essCut = ess > 0.06f ? deess * (1.0f - 0.06f / ess) : 0.0f;
            y[0] -= hiL * essCut; y[1] -= hiR * essCut;

            if (on (p.compOn))
            {
                const float e = comp (juce::jmax (std::abs (y[0]), std::abs (y[1])));
                const float over = juce::Decibels::gainToDecibels (e) - thr;
                const float g = juce::Decibels::decibelsToGain (makeup - (over > 0 ? over * slope : 0.0f));
                y[0] *= g; y[1] *= g;
            }
            if (drive > 0)
            {
                const float d = 1.0f + 5.0f * drive;
                for (float& s : y) s += drive * (std::tanh (s * d) / std::tanh (d) * 0.8f - s);
            }
            for (int c = 0; c < 2; ++c) x[c] += amt * (y[c] - x[c]);

            // --- DEMON: voz grave por doble cabezal + distorsión ---
            grain += (1.0f - ratio) / window; if (grain >= 1.0f) grain -= 1.0f;
            for (int c = 0; c < 2; ++c)
            {
                demon[c].push (x[c]);
                float s = 0;
                for (int h = 0; h < 2; ++h)
                {
                    float ph = grain + 0.5f * (float) h; if (ph >= 1.0f) ph -= 1.0f;
                    const float w = std::sin (juce::MathConstants<float>::pi * ph);
                    s += w * w * demon[c].read (2.0f + ph * window);
                }
                s = std::tanh (s * (1.0f + 3.0f * dmI)) / (1.0f + dmI);
                x[c] += dmM * (s - x[c]);
            }

            // --- VORTEX: chorus/flanger estéreo en movimiento ---
            lfo += (0.15f + 2.0f * vxI) / (float) sr; if (lfo >= 1.0f) lfo -= 1.0f;
            for (int c = 0; c < 2; ++c)
            {
                const float ph = juce::MathConstants<float>::twoPi * (lfo + 0.25f * (float) c);
                mod[c].push (x[c]);
                const float s = mod[c].read ((float) sr * (0.006f + 0.005f * vxI * std::sin (ph)));
                x[c] += vxM * 0.5f * (s - x[c]) * (1.0f + vxI * 0.5f);
            }

            // --- RÁFAGA: repite la primera semicorchea de cada pulso (stutter al tempo) ---
            const double inBeat = beat - std::floor (beat);
            const bool stutter = inBeat >= 1.0 - (rfI < 0.5f ? 0.25 : 0.5);
            for (int c = 0; c < 2; ++c)
            {
                burst[c].push (x[c]);
                if (stutter && rfM > 0)
                {
                    const double pos = std::fmod (inBeat * beatSecs * sr, burstLen);
                    const double edge = juce::jmin (1.0, pos / 96.0, (burstLen - pos) / 96.0);
                    const float s = burst[c].read ((float) burstLen) * (float) juce::jmax (0.0, edge);
                    x[c] += rfM * (s - x[c]);
                }
            }
            beat += 1.0 / (sr * beatSecs);

            // --- 777: doblador ancho ---
            dbl[0].push (x[0]); dbl[1].push (x[1]);
            if (tsM > 0)
            {
                const float wob = std::sin (juce::MathConstants<float>::twoPi * lfo) * 0.0012f * tsI;
                const float a = dbl[0].read ((float) sr * (0.011f + 0.012f * tsI + wob));
                const float b = dbl[1].read ((float) sr * (0.017f + 0.018f * tsI - wob));
                x[0] = (x[0] + tsM * a) / (1.0f + 0.4f * tsM);
                x[1] = (x[1] + tsM * b) / (1.0f + 0.4f * tsM);
            }

            // --- ambiente con ducking ---
            const float key = duckEnv (juce::jmax (std::abs (x[0]), std::abs (x[1])));
            const float dg = 1.0f - duck * juce::jlimit (0.0f, 1.0f, key * 6.0f);
            const float eL = echo[0].read (sEcho), eR = echo[1].read (sEcho);
            echo[0].push ((dly > 0 ? x[0] : 0.0f) + fb * eL);
            echo[1].push ((dly > 0 ? x[1] : 0.0f) + fb * eR);
            float rL = 0, rR = 0;
            reverb.process (rev > 0 ? x[0] : 0.0f, rev > 0 ? x[1] : 0.0f, rL, rR);
            x[0] += dg * (rev * rL + dly * eL);
            x[1] += dg * (rev * rR + dly * eR);

            // --- mix, salida y bypass suave ---
            const float outL = (dryL + sMix * (x[0] - dryL)) * sOut;
            const float outR = (dryR + sMix * (x[1] - dryR)) * sOut;
            L[i] = dryL + sWet * (outL - dryL);
            R[i] = dryR + sWet * (outR - dryR);
        }
    }

private:
    static constexpr int numFilters = 7;
    void updateFilters (const Values& p)
    {
        using C = juce::dsp::IIR::ArrayCoefficients<float>;
        const auto v = [] (const std::atomic<float>* a) { return a->load (std::memory_order_relaxed); };
        const auto g = [] (float db) { return juce::Decibels::decibelsToGain (db); };
        const bool eq = v (p.eqOn) > 0.5f;
        const float nyq = (float) sr * 0.45f;
        const std::array<float, 6> c[numFilters] {
            C::makeHighPass (sr, v (p.hpf), 0.707f),
            C::makeLowShelf (sr, 160.0f, 0.707f, g (eq ? v (p.eqLow) : 0.0f)),
            C::makePeakFilter (sr, v (p.eqMidFreq), 0.9f, g (eq ? v (p.eqMid) : 0.0f)),
            C::makeHighShelf (sr, juce::jmin (6500.0f, nyq), 0.707f, g (eq ? v (p.eqHigh) : 0.0f)),
            C::makePeakFilter (sr, 260.0f, 0.8f, g (v (p.bodyOn) > 0.5f ? v (p.body) : 0.0f)),
            C::makePeakFilter (sr, juce::jmin (3800.0f, nyq), 1.0f, g (v (p.presOn) > 0.5f ? v (p.presence) : 0.0f)),
            C::makeHighShelf (sr, juce::jmin (11000.0f, nyq), 0.707f, g (v (p.briOn) > 0.5f ? v (p.bright) : 0.0f)) };
        for (auto& ch : filters)
            for (int f = 0; f < numFilters; ++f)
                *ch[f].coefficients = c[f];   // no reserva memoria: mismo tamaño
    }

    double sr = 44100, beat = 0;
    juce::dsp::IIR::Filter<float> filters[2][numFilters];
    Line echo[2], mod[2], dbl[2], burst[2], demon[2];
    Reverb reverb;
    Follower comp, duckEnv, essEnv;
    float essL = 0, essR = 0, lfo = 0, grain = 0;
    float sIn = 1, sOut = 1, sWet = 1, sMix = 1, sEcho = 0;
    bool first = true;
};
}
