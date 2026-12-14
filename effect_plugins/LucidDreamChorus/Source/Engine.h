#pragma once
#include <juce_dsp/juce_dsp.h>
#include <array>

namespace lucid
{
using Frame = std::array<float, 2>;
enum Param { algorithm, rate, depth, delay, voices, feedback, width, colour, mix, gain,
             drift, phase, spread, cross, drive, shape, sync, solo, mute, bypass, count };
using Values = std::array<float, count>;
enum Mode { classic, analog, dimension, ensemble, modern, organic };

class Band
{
    struct Tap
    {
        float position{}, step{}, weight{}, weightStep{};
    };
    struct Voice
    {
        Tap taps[2];
        double angle = 0, fast = 0;
        float wander = 0, target = 0, speed = 0, level = 0, nextLevel = 0;
    };
    struct Bank
    {
        Voice v[8];
        int mode{}, number{}, wave{};
        float cutoff{}, saturation{};
        Frame filtered{};
    };
    std::array<Bank, 2> banks{};
    juce::AudioBuffer<float> buffer;
    juce::Random random{1};
    Frame feedbackPath{};
    int head = 0, active = 0, remaining = 0, fadeLength = 0, tick = 0;
    double fs = 44100;
    bool first = true;
    float smooth = 0;
    Values target{}, current{};
    static constexpr int stepSize = 16;
    juce::SmoothedValue<float> audibility, effect, trim;

    static float sine (double turns) { return float (std::sin (turns * juce::MathConstants<double>::twoPi)); }
    static float wrap (float x) { return x - std::floor (x); }
    static float wave (double turns, int shapeIndex)
    {
        auto t = wrap (float (turns));
        if (shapeIndex == 1) return 1.f - 4.f * std::abs (t - .5f);
        if (shapeIndex == 2) return std::tanh (2.5f * sine (t));
        return sine (t);
    }

    // Four-point Hermite reads. The duplicated boundary samples keep all taps contiguous.
    float read (int ch, float samples) const
    {
        // Wrap integer indices only. Adding the ring size to a tiny negative
        // float can round up to size and put the fourth tap past the guard.
        const int whole = int (samples);
        int i = head - whole - 1;
        int size = buffer.getNumSamples() - 3;
        if (i < 0) i += size;
        const float* p = buffer.getReadPointer (ch) + i + 1;
        float t = 1.f - (samples - float (whole));
        float c = .5f * (p[1] - p[-1]);
        float a = .5f * (p[2] - p[-1]) + 1.5f * (p[0] - p[1]);
        float b = p[1] - p[0] - c - a;
        return ((a*t + b)*t + c)*t + p[0];
    }

    void configure (Bank& b)
    {
        b = {};
        b.mode = int (target[algorithm]);
        b.number = int (target[voices]);
        b.wave = int (target[shape]);
        for (int i = 0; i < b.number; ++i)
        {
            auto& v = b.v[i];
            v.angle = double (i) / b.number;
            v.fast = wrap (i * .618f + .15f);
            v.speed = 1.f + (random.nextFloat() - .5f) * .47f;
            v.target = 2.f * random.nextFloat() - 1.f;
            v.nextLevel = 2.f * random.nextFloat() - 1.f;
        }
        update (b, true);
    }

    void update (Bank& b, bool initialise)
    {
        auto& p = current;
        const float dt = float (stepSize / fs);
        float variance = p[drift] * .01f;
        float excursion = std::min (.85f * p[delay], 4.8f) * p[depth] * .01f;
        b.saturation = p[drive] * .025f + (b.mode == analog ? .65f : 0.f);
        float hz = b.mode == analog ? 9000.f - 75.f * p[delay] : (b.mode == ensemble ? 12000.f : 21000.f);
        b.cutoff = 1.f - std::exp (-6.283185f * hz / float (fs));
        Frame norm{};
        for (int i = 0; i < b.number; ++i)
        {
            auto& v = b.v[i];
            if (random.nextFloat() < dt * 1.8f)
            {
                v.target = random.nextFloat() * 2.f - 1.f;
                v.nextLevel = random.nextFloat() * 2.f - 1.f;
            }
            v.wander += (v.target - v.wander) * dt * 3.f;
            v.level += (v.nextLevel - v.level) * dt * 2.f;
            float offset = b.number == 1 ? 0.f : 2.f * i / (b.number - 1) - 1.f;
            float pan = offset * .006f * p[spread];
            if (b.mode == organic) pan += v.level * .15f;
            double freq = p[rate] * (b.mode == organic ? v.speed : 1.f + variance * .15f * offset);
            v.angle = std::fmod (v.angle + dt * freq, 1.);
            v.fast = std::fmod (v.fast + dt * (freq * 4.93 + .48), 1.);
            for (int ch = 0; ch < 2; ++ch)
            {
                auto& tap = v.taps[ch];
                double a = v.angle + ch * p[phase] / 360.;
                float lfo = wave (a, b.wave);
                float modulation = lfo;
                switch (b.mode)
                {
                    case analog: modulation = .68f*lfo + .32f*wave (a, 1) + .065f*sine (v.fast); break;
                    case dimension: modulation = .29f * wave (v.angle + ch*.5 + ch*p[phase]/1440., b.wave); break;
                    case ensemble: modulation = .72f*lfo + .28f*wave (v.fast + ch*.33, 0); break;
                    case modern: modulation = .84f*lfo + .16f*sine (a*2 + offset); break;
                    case organic: modulation = .36f*lfo + .74f*v.wander + .15f*sine (v.fast + ch*.2); break;
                    default: break;
                }
                float ms = p[delay] * (1.f + offset * p[spread] * .0027f)
                         + excursion * (modulation + variance * .55f * v.wander);
                float pos = std::clamp (ms * .001f * float (fs), 3.f, float (buffer.getNumSamples()-7));
                if (initialise) tap.position = pos;
                tap.step = (pos - tap.position) / stepSize;
                float w = (1.f + (ch ? pan : -pan)) * (b.mode == organic ? 1.f + .18f*v.level : 1.f);
                norm[ch] += w;
                tap.weightStep = w;
            }
        }
        for (int i = 0; i < b.number; ++i)
            for (int ch = 0; ch < 2; ++ch)
            {
                auto& tap = b.v[i].taps[ch];
                float w = tap.weightStep / norm[ch];
                if (initialise) tap.weight = w;
                tap.weightStep = (w - tap.weight) / stepSize;
            }
    }

    Frame render (Bank& b)
    {
        Frame out{};
        for (int i = 0; i < b.number; ++i)
            for (int ch = 0; ch < 2; ++ch)
            {
                auto& t = b.v[i].taps[ch];
                out[ch] += read (ch, t.position) * t.weight;
                t.position += t.step;
                t.weight += t.weightStep;
            }
        for (int ch = 0; ch < 2; ++ch)
        {
            auto& x = out[ch];
            auto& low = b.filtered[ch];
            low += b.cutoff * (x-low);
            if (b.mode == analog || b.mode == ensemble) x = low;
            if (b.saturation > .0001f)
                x = std::tanh (x * b.saturation) / b.saturation;
        }
        return out;
    }

    Frame toneLow{};
    float toneAlpha{};
public:
    std::array<std::atomic<float>, 8> trajectory{};
    void prepare (double sr, int seed)
    {
        fs = sr;
        random.setSeed (seed);
        buffer.setSize (2, int (.09 * sr) + 12);
        smooth = 1.f - std::exp (-stepSize / (.025f * float (fs)));
        toneAlpha = 1.f - std::exp (-6.283185f * 1900.f / float (fs));
        fadeLength = int (.022 * fs);
        for (auto* s : { &audibility, &effect, &trim }) s->reset (sr, .012);
        reset();
    }

    void reset()
    {
        buffer.clear();
        feedbackPath = toneLow = {};
        first = true;
        active = tick = remaining = head = 0;
    }

    void set (Values p, float dream, bool audible, float tempo)
    {
        p[depth] += dream * (100.f - p[depth]) * .55f;
        p[drift] += dream * (100.f - p[drift]);
        p[spread] += dream * (100.f - p[spread]);
        p[width] += dream * (200.f - p[width]) * .55f;
        p[colour] -= dream * (p[colour] + 100.f) * .32f;
        if (int div = int (p[sync]); div > 0) p[rate] = tempo / (60.f * float (1 << (div-1)) * .5f);
        target = p;
        auto ramp = [this] (auto& s, float x)
        {
            if (first) s.setCurrentAndTargetValue (x);
            else s.setTargetValue (x);
        };
        ramp (audibility, audible ? 1.f : 0.f);
        ramp (effect, p[bypass] > .5f ? 0.f : p[mix] * .01f);
        ramp (trim, p[bypass] > .5f ? 1.f : juce::Decibels::decibelsToGain (p[gain]));
        if (first)
        {
            current = target;
            configure (banks[active]);
            first = false;
        }
    }

    Frame process (Frame in)
    {
        if (tick == 0)
        {
            auto& b = banks[active];
            for (int i = 0; i < count; ++i) current[i] += smooth * (target[i] - current[i]);
            update (b, false);
            if (remaining > 0) update (banks[1-active], false);
            else if (b.mode != int (target[algorithm]) || b.number != int (target[voices]) || b.wave != int (target[shape]))
            {
                configure (banks[1-active]);
                remaining = fadeLength;
            }
        }
        tick = (tick + 1) % stepSize;
        int size = buffer.getNumSamples() - 3;
        for (int ch = 0; ch < 2; ++ch)
        {
            auto* p = buffer.getWritePointer (ch);
            p[head+1] = in[ch] + feedbackPath[ch];
            if (head < 2) p[size+1+head] = p[head+1];
            if (head == size-1) p[0] = p[size];
        }
        Frame wet = render (banks[active]);
        if (remaining > 0)
        {
            auto next = render (banks[1-active]);
            for (int c = 0; c < 2; ++c) wet[c] += (next[c]-wet[c]) * (1.f - float (remaining) / fadeLength);
            if (--remaining == 0) active = 1-active;
        }
        if (++head == size) head = 0;
        float blend = effect.getNextValue(), level = audibility.getNextValue() * trim.getNextValue();
        float fb = current[feedback] * .01f, x = current[cross] * .01f;
        float mid = .5f * (wet[0] + wet[1]);
        Frame out{};
        for (int ch = 0; ch < 2; ++ch)
        {
            // Take feedback before width, tone and gain to keep the loop bounded.
            float loop = wet[ch] + x * (wet[1-ch] - wet[ch]);
            feedbackPath[ch] = fb * loop / (1.f + .22f * std::abs (loop));
            float value = mid + current[width] * .01f * (wet[ch] - mid);
            toneLow[ch] += toneAlpha * (value - toneLow[ch]);
            value += current[colour] * .009f * (value - toneLow[ch]);
            out[ch] = level * (in[ch] + blend * (value - in[ch]));
        }
        return out;
    }

    void publish()
    {
        auto& b = banks[active];
        for (int i = 0; i < 8; ++i)
            trajectory[i].store (i < b.number ? b.v[i].taps[0].position * 1000.f / float (fs) : 0.f,
                                 std::memory_order_relaxed);
    }
};
}
