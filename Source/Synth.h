#pragma once
// Built-in sound engine and sequencer.
// Sounds: keys, warm pad, pluck, bell, organ, lead keys, flute, saw lead, 808 (with slides), round bass, drums.
// Player turns a Pattern into notes (swing, rolls, humanize). Used live and for WAV export.
#include <JuceHeader.h>
#include <cmath>
#include "Core.h"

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

enum class VT { Keys, Pad, Pluck, Bell, Organ, LKeys, Flute, Saw, B808, BTri, Kick, Snare, Hat };

inline VT chordVT (int s) { static const VT m[] = { VT::Keys, VT::Pad, VT::Pluck, VT::Bell, VT::Organ }; return m[juce::jlimit (0, 4, s)]; }
inline VT leadVT (int s)  { static const VT m[] = { VT::Bell, VT::LKeys, VT::Pluck, VT::Flute, VT::Saw }; return m[juce::jlimit (0, 4, s)]; }

struct Voice
{
    bool on = false; VT type = VT::Keys;
    int delay = 0; long age = 0; long dur = 0; int note = 0;
    float f = 440, fromF = 0, vel = 1, ph1 = 0, ph2 = 0, ph3 = 0;
    SVF flt; juce::Random rnd;
};

class Synth
{
public:
    void prepare (double sampleRate) { sr = (float) sampleRate; allOff(); }
    void allOff() { for (auto& v : voices) v.on = false; }

    void trigger (VT type, int note, float vel, int delaySamples, long durSamples, int fromNote = -1)
    {
        Voice* v = nullptr; long oldest = -1;
        for (auto& x : voices) if (! x.on) { v = &x; break; }
        if (v == nullptr) for (auto& x : voices) if (x.age > oldest) { oldest = x.age; v = &x; }
        v->on = true; v->type = type; v->delay = std::max (0, delaySamples); v->age = 0;
        v->dur = std::max (1L, durSamples); v->note = note; v->vel = vel;
        v->f = hz (note); v->fromF = fromNote >= 0 ? hz (fromNote) : 0.0f;
        v->ph1 = v->ph2 = v->ph3 = 0; v->flt.reset();
        switch (type)
        {
            case VT::Snare: v->flt.set (1800, 1.2f, sr); break;
            case VT::Hat:   v->flt.set (7500, 0.8f, sr); break;
            case VT::BTri:  v->flt.set (700, 0.7f, sr); break;
            case VT::Keys:  v->flt.set (2400, 0.7f, sr); break;
            case VT::Pad:   v->flt.set (1500, 0.7f, sr); break;
            case VT::Saw:   v->flt.set (2600, 0.9f, sr); break;
            default: break;
        }
    }

    void render (juce::AudioBuffer<float>& buf, int start, int n, float gain)
    {
        auto* L = buf.getWritePointer (0);
        auto* R = buf.getNumChannels() > 1 ? buf.getWritePointer (1) : nullptr;
        for (int i = start; i < start + n; ++i)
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
    std::array<Voice, 96> voices;

    static float hz (int n) { return 440.0f * std::pow (2.0f, (float) (n - 69) / 12.0f); }
    static float tri (float ph) { return 1.0f - 4.0f * std::abs (ph - 0.5f); }
    static float saw (float ph) { return 2.0f * ph - 1.0f; }
    static float wrap (float p) { return p - std::floor (p); }
    static float rel (float t, float d, float tau) { return t < d ? 1.0f : std::exp (-(t - d) / tau); }

    float tick (Voice& v)
    {
        if (v.delay > 0) { --v.delay; return 0; }
        float t = (float) v.age / sr, d = (float) v.dur / sr, out = 0, lp, bp, hp;
        ++v.age;
        switch (v.type)
        {
            case VT::Keys: case VT::Pad:
            {
                bool pad = v.type == VT::Pad;
                float a = pad ? 0.06f : 0.015f, su = pad ? 0.7f : 0.45f;
                float env = t < a ? t / a : su + (1 - su) * std::exp (-(t - a) / 0.35f);
                env *= rel (t, d, pad ? 0.25f : 0.12f);
                v.ph1 = wrap (v.ph1 + v.f * 0.99769f / sr); v.ph2 = wrap (v.ph2 + v.f * 2 / sr);
                v.flt.proc (tri (v.ph1) + 0.25f * std::sin (twoPi * v.ph2), lp, bp, hp);
                out = lp * env * v.vel;
                if (t > d + 1.2f) v.on = false;
                break;
            }
            case VT::Pluck:
            {
                v.ph1 = wrap (v.ph1 + v.f / sr);
                if ((v.age & 31) == 1) v.flt.set (300 + 4500 * std::exp (-t / 0.12f), 0.8f, sr);
                v.flt.proc (saw (v.ph1), lp, bp, hp);
                float env = (t < 0.004f ? t / 0.004f : std::exp (-(t - 0.004f) / 0.35f)) * rel (t, d, 0.06f);
                out = lp * env * v.vel * 1.4f;
                if (t > d + 0.4f || t > 2.5f) v.on = false;
                break;
            }
            case VT::Bell:
            {
                v.ph1 = wrap (v.ph1 + v.f / sr); v.ph2 = wrap (v.ph2 + v.f * 3.5f / sr);
                float idx = 1.2f * std::exp (-t / 0.25f);
                float env = (t < 0.005f ? t / 0.005f : std::exp (-(t - 0.005f) / 0.45f)) * rel (t, d, 0.08f);
                out = std::sin (twoPi * v.ph1 + idx * std::sin (twoPi * v.ph2)) * env * v.vel;
                if (t > d + 0.6f) v.on = false;
                break;
            }
            case VT::Organ:
            {
                v.ph1 = wrap (v.ph1 + v.f / sr); v.ph2 = wrap (v.ph2 + v.f * 2 / sr); v.ph3 = wrap (v.ph3 + v.f * 3 / sr);
                float trem = 1.0f + 0.06f * std::sin (twoPi * 5.5f * t);
                float env = (t < 0.012f ? t / 0.012f : 1.0f) * rel (t, d, 0.08f);
                out = (0.6f * std::sin (twoPi * v.ph1) + 0.3f * std::sin (twoPi * v.ph2) + 0.15f * std::sin (twoPi * v.ph3)) * env * trem * v.vel;
                if (t > d + 0.6f) v.on = false;
                break;
            }
            case VT::LKeys:
            {
                v.ph1 = wrap (v.ph1 + v.f / sr); v.ph2 = wrap (v.ph2 + v.f * 1.00405f / sr);
                float env = (t < 0.01f ? t / 0.01f : 0.5f + 0.5f * std::exp (-(t - 0.01f) / 0.3f)) * rel (t, d, 0.08f);
                if ((v.age & 31) == 1) v.flt.set (1200 + 2300 * std::exp (-t / 0.2f), 0.7f, sr);
                v.flt.proc (tri (v.ph1) + std::sin (twoPi * v.ph2), lp, bp, hp);
                out = lp * env * v.vel;
                if (t > d + 0.6f) v.on = false;
                break;
            }
            case VT::Flute:
            {
                float vib = t > 0.2f ? 1.0f + 0.004f * std::sin (twoPi * 5.0f * t) : 1.0f;
                v.ph1 = wrap (v.ph1 + v.f * vib / sr);
                float env = (t < 0.06f ? t / 0.06f : 0.85f + 0.15f * std::exp (-(t - 0.06f) / 0.2f)) * rel (t, d, 0.1f);
                float breath = (v.rnd.nextFloat() * 2 - 1) * 0.03f;
                out = (std::sin (twoPi * v.ph1) + 0.08f * std::sin (2 * twoPi * v.ph1) + breath) * env * v.vel * 1.2f;
                if (t > d + 0.6f) v.on = false;
                break;
            }
            case VT::Saw:
            {
                v.ph1 = wrap (v.ph1 + v.f * 1.0035f / sr); v.ph2 = wrap (v.ph2 + v.f * 0.9965f / sr);
                v.flt.proc (0.5f * (saw (v.ph1) + saw (v.ph2)), lp, bp, hp);
                float env = (t < 0.01f ? t / 0.01f : 0.7f + 0.3f * std::exp (-(t - 0.01f) / 0.3f)) * rel (t, d, 0.08f);
                out = lp * env * v.vel * 0.9f;
                if (t > d + 0.5f) v.on = false;
                break;
            }
            case VT::B808:
            {
                float fr = v.fromF > 0 ? v.f * std::pow (v.fromF / v.f, 1.0f - std::min (t, 0.07f) / 0.07f)   // slide from the last note
                                       : v.f * std::pow (1.5f, 1.0f - std::min (t, 0.06f) / 0.06f);          // punch
                v.ph1 = wrap (v.ph1 + fr / sr);
                float tau = std::min (d, 1.6f) / 3.0f;
                float env = t < 0.006f ? t / 0.006f : (t < 0.05f ? 1.0f : std::exp (-(t - 0.05f) / tau));
                env *= rel (t, d, 0.03f);
                out = std::tanh (2.5f * std::sin (twoPi * v.ph1)) * 0.4f * env * v.vel;
                if (t > d + 0.3f) v.on = false;
                break;
            }
            case VT::BTri:
            {
                v.ph1 = wrap (v.ph1 + v.f / sr);
                float env = t < 0.01f ? t / 0.01f * 0.34f : 0.2f + 0.14f * std::exp (-(t - 0.01f) / 0.3f);
                env *= rel (t, d, 0.05f);
                v.flt.proc (tri (v.ph1), lp, bp, hp);
                out = lp * env * v.vel;
                if (t > d + 0.3f) v.on = false;
                break;
            }
            case VT::Kick:
            {
                float fr = 140.0f * std::pow (42.0f / 140.0f, std::min (t, 0.12f) / 0.12f);
                v.ph1 = wrap (v.ph1 + fr / sr);
                out = std::sin (twoPi * v.ph1) * 0.7f * std::pow (0.001f / 0.7f, t / 0.35f) * v.vel;
                if (t > 0.4f) v.on = false;
                break;
            }
            case VT::Snare:
            {
                v.flt.proc (v.rnd.nextFloat() * 2 - 1, lp, bp, hp);
                out = bp * 0.72f * std::pow (0.001f / 0.45f, t / 0.18f) * v.vel;
                if (t > 0.2f) v.on = false;
                break;
            }
            case VT::Hat:
            {
                v.flt.proc (v.rnd.nextFloat() * 2 - 1, lp, bp, hp);
                out = hp * 0.16f * std::pow (0.001f / 0.16f, t / 0.045f) * v.vel;
                if (t > 0.07f) v.on = false;
                break;
            }
        }
        return out;
    }
};

// Plays a Pattern: one call per audio block, positions in 16th steps.
class Player
{
public:
    int lastLoop = 0;

    void schedule (Synth& synth, const Pattern& P, double start, double end, double sps, double sr)
    {
        const int tot = P.total;
        if (tot <= 0) return;
        for (long k = (long) std::floor (start) - 8; k <= (long) std::ceil (end); ++k)
        {
            if (k < 0) continue;
            int ls = (int) (k % tot), ib = ls % 16, loop = (int) (k / tot);
            double sw = (ib & 1) ? P.swing : 0.0;
            for (auto& e : P.byStep[(size_t) ls])
            {
                double t = (double) k + sw + e.sub;
                if (t < start || t >= end) continue;
                lastLoop = loop;
                int off = (int) ((t - start) / sps);
                float vel = e.vel;
                if (P.human > 0)
                {
                    off += (int) (rnd.nextFloat() * P.human * 0.012f * (float) sr);
                    vel *= 1.0f + (rnd.nextFloat() * 2 - 1) * 0.2f * P.human;
                }
                long dur = (long) (e.len / sps);
                bool intro = P.entry && loop == 0 && e.block == 0;
                switch (e.part)
                {
                    case 0: if (P.chordsOn) synth.trigger (chordVT (P.chordSnd), e.note, vel, off, (long) ((double) dur * 0.97)); break;
                    case 1: if (P.drums) synth.trigger (P.b808 ? VT::B808 : VT::BTri, e.note, 1.0f, off, dur, P.slide ? e.from : -1); break;
                    case 2: if (P.melOn && ! intro) synth.trigger (leadVT (P.melSnd), e.note, 0.17f * vel, off, (long) ((double) dur * 0.95)); break;
                    case 6: if (P.counterOn && ! intro) synth.trigger (leadVT (P.ctrSnd), e.note, 0.11f * vel, off, (long) ((double) dur * 0.95)); break;
                    case 3: if (P.drums) synth.trigger (VT::Kick, 0, vel, off, 1); break;
                    case 4: if (P.drums) synth.trigger (VT::Snare, 0, vel, off, 1); break;
                    case 5: if (P.drums) synth.trigger (VT::Hat, 0, vel, off, 1); break;
                    default: break;
                }
            }
        }
    }

private:
    juce::Random rnd;
};

// Offline render of a pattern for WAV export.
inline juce::AudioBuffer<float> renderPattern (const Pattern& P, int passes, double sr, float gain)
{
    Synth synth; synth.prepare (sr);
    Player player;
    const double sps = P.bpm / 60.0 * 4.0 / sr;
    const int bodySamples = (int) std::ceil ((double) P.total * passes / sps);
    const int total = bodySamples + (int) (sr * 1.5);
    juce::AudioBuffer<float> out (2, total);
    out.clear();
    const int bs = 512;
    for (int pos = 0; pos < total; pos += bs)
    {
        int n = std::min (bs, total - pos);
        double start = pos * sps, end = (pos + n) * sps;
        if (pos < bodySamples) player.schedule (synth, P, start, std::min (end, (double) P.total * passes), sps, sr);
        synth.render (out, pos, n, gain);
    }
    return out;
}
} // namespace oc
