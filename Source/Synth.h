#pragma once
// Small built-in sound engine: keys/pad chords, 808 or round bass, bell or keys lead, simple drums.
#include <JuceHeader.h>
#include <cmath>

namespace oc
{
struct SVF
{
    float a1 = 0, a2 = 0, a3 = 0, k = 1, ic1 = 0, ic2 = 0;
    void set (float fc, float q, float sr)
    {
        float g = std::tan (juce::MathConstants<float>::pi * juce::jlimit (20.0f, sr * 0.45f, fc) / sr);
        k = 1.0f / q; a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    void reset() { ic1 = ic2 = 0; }
    void proc (float v0, float& lp, float& bp, float& hp)
    {
        float v3 = v0 - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2; lp = v2; bp = v1; hp = v0 - k * v1 - v2;
    }
};

enum class VT { Pad, Pad808, B808, BTri, Bell, Keys, Kick, Snare, Hat };

struct Voice
{
    bool on = false; VT type = VT::Pad;
    int delay = 0; long age = 0; long dur = 0; int note = 0;
    float f = 440, vel = 1, ph1 = 0, ph2 = 0, ph3 = 0;
    SVF flt; juce::Random rnd;
};

class Synth
{
public:
    void prepare (double sampleRate) { sr = (float) sampleRate; for (auto& v : voices) v.on = false; }
    void allOff() { for (auto& v : voices) v.on = false; }

    void trigger (VT type, int note, float vel, int delaySamples, long durSamples)
    {
        Voice* v = nullptr; long oldest = -1;
        for (auto& x : voices) if (! x.on) { v = &x; break; }
        if (v == nullptr) for (auto& x : voices) if (x.age > oldest) { oldest = x.age; v = &x; }
        v->on = true; v->type = type; v->delay = std::max (0, delaySamples); v->age = 0;
        v->dur = std::max (1L, durSamples); v->note = note; v->vel = vel;
        v->f = 440.0f * std::pow (2.0f, (note - 69) / 12.0f);
        v->ph1 = v->ph2 = v->ph3 = 0; v->flt.reset();
        if (type == VT::Snare) v->flt.set (1800, 1.2f, sr);
        if (type == VT::Hat)   v->flt.set (7500, 0.8f, sr);
        if (type == VT::BTri)  v->flt.set (700, 0.7f, sr);
        if (type == VT::Pad)   v->flt.set (2400, 0.7f, sr);
        if (type == VT::Pad808) v->flt.set (1500, 0.7f, sr);
    }

    void render (juce::AudioBuffer<float>& buf, int n, float gain)
    {
        auto* L = buf.getWritePointer (0);
        auto* R = buf.getNumChannels() > 1 ? buf.getWritePointer (1) : nullptr;
        for (int i = 0; i < n; ++i)
        {
            float s = 0;
            for (auto& v : voices) if (v.on) s += tick (v);
            s = std::tanh (s * 0.9f) * gain;
            L[i] += s; if (R) R[i] += s;
        }
    }

private:
    static constexpr float twoPi = juce::MathConstants<float>::twoPi;
    float sr = 44100;
    std::array<Voice, 72> voices;

    static float tri (float ph) { return 1.0f - 4.0f * std::abs (ph - 0.5f); }
    static float wrap (float p) { return p - std::floor (p); }
    static float rel (float t, float d, float tau) { return t < d ? 1.0f : std::exp (-(t - d) / tau); }

    float tick (Voice& v)
    {
        if (v.delay > 0) { --v.delay; return 0; }
        float t = (float) v.age / sr, d = (float) v.dur / sr, out = 0, lp, bp, hp;
        ++v.age;
        switch (v.type)
        {
            case VT::Pad: case VT::Pad808:
            {
                bool dark = v.type == VT::Pad808;
                float a = dark ? 0.06f : 0.015f, su = dark ? 0.7f : 0.45f;
                float env = t < a ? t / a : su + (1 - su) * std::exp (-(t - a) / 0.35f);
                env *= rel (t, d, 0.12f);
                v.ph1 = wrap (v.ph1 + v.f * 0.99769f / sr); v.ph2 = wrap (v.ph2 + v.f * 2 / sr);
                float x = tri (v.ph1) + 0.25f * std::sin (twoPi * v.ph2);
                v.flt.proc (x, lp, bp, hp);
                out = lp * env * v.vel;
                if (t > d + 0.8f) v.on = false;
                break;
            }
            case VT::B808:
            {
                float fr = v.f * std::pow (1.5f, 1.0f - std::min (t, 0.06f) / 0.06f);
                v.ph1 = wrap (v.ph1 + fr / sr);
                float tau = std::min (d, 1.6f) / 3.0f;
                float env = t < 0.006f ? t / 0.006f : (t < 0.05f ? 1.0f : std::exp (-(t - 0.05f) / tau));
                env *= rel (t, d, 0.03f);
                out = std::tanh (2.5f * std::sin (twoPi * v.ph1)) * 0.8f * 0.5f * env;
                if (t > d + 0.3f) v.on = false;
                break;
            }
            case VT::BTri:
            {
                v.ph1 = wrap (v.ph1 + v.f / sr);
                float env = t < 0.01f ? t / 0.01f * 0.34f : 0.2f + 0.14f * std::exp (-(t - 0.01f) / 0.3f);
                env *= rel (t, d, 0.05f);
                v.flt.proc (tri (v.ph1), lp, bp, hp);
                out = lp * env;
                if (t > d + 0.3f) v.on = false;
                break;
            }
            case VT::Bell:
            {
                v.ph1 = wrap (v.ph1 + v.f / sr); v.ph2 = wrap (v.ph2 + v.f * 3.5f / sr);
                float idx = 1.2f * std::exp (-t / 0.25f);
                float env = (t < 0.005f ? t / 0.005f : std::exp (-(t - 0.005f) / 0.45f)) * rel (t, d, 0.08f);
                out = std::sin (twoPi * v.ph1 + idx * std::sin (twoPi * v.ph2)) * env * 0.17f * v.vel;
                if (t > d + 0.6f) v.on = false;
                break;
            }
            case VT::Keys:
            {
                v.ph1 = wrap (v.ph1 + v.f / sr); v.ph2 = wrap (v.ph2 + v.f * 1.00405f / sr);
                float env = (t < 0.01f ? t / 0.01f : 0.5f + 0.5f * std::exp (-(t - 0.01f) / 0.3f)) * rel (t, d, 0.08f);
                if ((v.age & 31) == 1) v.flt.set (1200 + 2300 * std::exp (-t / 0.2f), 0.7f, sr);
                v.flt.proc (tri (v.ph1) + std::sin (twoPi * v.ph2), lp, bp, hp);
                out = lp * env * 0.17f * v.vel;
                if (t > d + 0.6f) v.on = false;
                break;
            }
            case VT::Kick:
            {
                float fr = 140.0f * std::pow (42.0f / 140.0f, std::min (t, 0.12f) / 0.12f);
                v.ph1 = wrap (v.ph1 + fr / sr);
                out = std::sin (twoPi * v.ph1) * 0.7f * std::pow (0.001f / 0.7f, t / 0.35f);
                if (t > 0.4f) v.on = false;
                break;
            }
            case VT::Snare:
            {
                v.flt.proc (v.rnd.nextFloat() * 2 - 1, lp, bp, hp);
                out = bp * 0.45f * std::pow (0.001f / 0.45f, t / 0.18f) * 1.6f;
                if (t > 0.2f) v.on = false;
                break;
            }
            case VT::Hat:
            {
                v.flt.proc (v.rnd.nextFloat() * 2 - 1, lp, bp, hp);
                out = hp * 0.16f * std::pow (0.001f / 0.16f, t / 0.045f);
                if (t > 0.07f) v.on = false;
                break;
            }
        }
        return out;
    }
};
} // namespace oc
