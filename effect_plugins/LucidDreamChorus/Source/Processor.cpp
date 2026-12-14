#include "Processor.h"

namespace lucid
{
using namespace juce;
static AudioProcessorValueTreeState::ParameterLayout layout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    auto add = [&] (String key, String label, float min, float max, float def, float step, float centre = 0)
    {
        NormalisableRange<float> r (min, max, step);
        if (centre > min && centre < max && centre != 0) r.setSkewForCentre (centre);
        l.add (std::make_unique<AudioParameterFloat> (ParameterID {key,1}, label, r, def));
    };
    for (int i = 0; i < numGlobals; ++i)
    {
        auto n = globals[i];
        if (i == multi || i == off) l.add (std::make_unique<AudioParameterBool> (ParameterID{n,1}, n, false));
        else if (i == lo || i == hi) add (n,n,20,20000,i == lo ? 200.f : 4000.f,1,1000);
        else if (i == input || i == output) add (n,n,-24,24,0,.1f);
        else add (n,n,0,100,i == dream ? 15.f : 100.f,.1f);
    }
    for (int b = 0; b < 4; ++b)
    {
        auto name = [b] (int i) { return bands[b] + " " + names[i]; };
        auto knob = [&] (int i, float min, float max, float def, float step = .1f, float centre = 0)
        {
            add (id (b,i), name(i), min, max, def, step, centre);
        };
        auto choice = [&] (int i, const StringArray& items, int def)
        {
            l.add (std::make_unique<AudioParameterChoice> (ParameterID{id(b,i),1},name(i),items,def));
        };
        const int mode[] { classic, organic, dimension, ensemble };
        choice (algorithm, modes, mode[b]);
        knob (rate,.01f,10,.35f,.01f,.65f);
        knob (depth,0,100,40);
        knob (delay,1,50,15);
        l.add (std::make_unique<AudioParameterInt> (ParameterID{id(b,voices),1},name(voices),1,8,defaults[mode[b]]));
        knob (feedback,-95,95,5);
        knob (width,0,200,100);
        knob (colour,-100,100,0);
        knob (mix,0,100,b == 1 ? 12.f : 35.f);
        knob (gain,-24,24,0);
        knob (drift,0,100,12);
        knob (phase,0,360,90,1);
        knob (spread,0,100,45);
        knob (cross,0,100,0);
        knob (drive,0,100,0);
        choice (shape, {"Sine", "Triangle", "Soft Square"}, 0);
        choice (sync, {"Free", "1/8", "1/4", "1/2", "1 bar", "2 bars", "4 bars"}, 0);
        for (int i = solo; i <= bypass; ++i)
            l.add (std::make_unique<AudioParameterBool> (ParameterID{id(b,i),1},name(i),false));
    }
    return l;
}

Processor::Processor() : AudioProcessor (BusesProperties()
    .withInput ("Input", AudioChannelSet::stereo(), true)
    .withOutput ("Output", AudioChannelSet::stereo(), true)), state (*this,nullptr,"LucidDream",layout())
{
    for (int b = 0; b < 4; ++b)
        for (int i = 0; i < count; ++i) params[b][i] = state.getRawParameterValue (id (b,i));
    for (int i = 0; i < numGlobals; ++i) control[i] = state.getRawParameterValue (globals[i]);
}

void Processor::setValue (const String& key, float v)
{
    auto* param = state.getParameter (key);
    param->beginChangeGesture();
    param->setValueNotifyingHost (param->convertTo0to1 (v));
    param->endChangeGesture();
}

void Processor::loadPreset (int index)
{
    for (auto* p : getParameters())
    {
        if (p == state.getParameter (globals[input]) || p == state.getParameter (globals[output])
            || p == state.getParameter (globals[off])) continue;
        if (p->getValue() != p->getDefaultValue())
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->getDefaultValue());
            p->endChangeGesture();
        }
    }
    preset.store (index);
    auto configure = [this] (int b, int mode, float speed, float amount, float time, float wet, float stereo)
    {
        setValue (id(b, algorithm), float(mode));
        setValue (id(b, voices), float(defaults[mode]));
        setValue (id(b, rate), speed);
        setValue (id(b, depth), amount);
        setValue (id(b, delay), time);
        setValue (id(b, mix), wet);
        setValue (id(b, width), stereo);
    };
    switch (index)
    {
        case 1:
            setValue (globals[multi], 1);
            setValue (globals[dream], 42);
            configure (1, organic, .15f, 14, 18, 6, 58);
            configure (2, dimension, .42f, 46, 13, 42, 125);
            configure (3, ensemble, .26f, 34, 21, 57, 138);
            break;
        case 2: configure (0, analog, .58f, 45, 12, 44, 105); setValue (id(0,drive), 52); break;
        case 3: configure (0, dimension, .29f, 38, 10, 46, 154); break;
        case 4: configure (0, ensemble, .48f, 37, 19, 52, 127); break;
        case 5: configure (0, organic, .21f, 49, 24, 55, 130); setValue (id(0, drift), 62); break;
        case 6: configure (0, modern, .72f, 34, 8, 34, 147); setValue (id(0,colour), 37); break;
        case 7:
            setValue (globals[multi], 1);
            setValue (globals[dream], 68);
            configure (1, classic, .13f, 18, 9, 7, 65);
            configure (2, analog, .32f, 36, 17, 50, 110);
            configure (3, organic, .62f, 48, 29, 60, 145);
            break;
    }
}

bool Processor::isBusesLayoutSupported (const BusesLayout& l) const
{
    auto in = l.getMainInputChannelSet();
    return in == l.getMainOutputChannelSet() && (in == AudioChannelSet::stereo() || in == AudioChannelSet::mono());
}

void Processor::prepareToPlay (double sr, int block)
{
    for (int b = 0; b < 4; ++b) engine[b].prepare (sr, 4861 + b * 307);
    for (auto& level : levels) level.reset (sr, .025);
    alignLow.setType (dsp::LinkwitzRileyFilterType::allpass);
    for (auto* filter : { &lower, &upper, &alignLow }) filter->prepare ({sr, uint32 (std::max (block,1)), 2});
    reset();
}

void Processor::reset()
{
    for (auto& band : engine) band.reset();
    for (auto* filter : { &lower, &upper, &alignLow }) filter->reset();
    start = true;
    filterTick = 0;
}

void Processor::processBlock (AudioBuffer<float>& audio, MidiBuffer&)
{
    ScopedNoDenormals guard;
    if (!audio.getNumChannels()) return;
    float tempo = 120;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
            if (auto bpm = pos->getBpm()) tempo = jlimit (10.f, 500.f, float (*bpm));

    for (int i = 0; i < numGlobals; ++i)
    {
        float valueNow = global(i);
        if (i == input || i == output) valueNow = Decibels::decibelsToGain (valueNow);
        if (i == globalMix || i == dream) valueNow *= .01f;
        if (start) levels[i].setCurrentAndTargetValue (valueNow);
        else levels[i].setTargetValue (valueNow);
    }
    start = false;
    bool soloed = value(1,solo) + value(2,solo) + value(3,solo) > .5f;
    for (int b = 0; b < 4; ++b)
    {
        Values p;
        for (int i = 0; i < count; ++i) p[i] = value(b,i);
        engine[b].set (p, levels[dream].getTargetValue(),
                       p[mute] < .5f && (b == 0 || !soloed || p[solo] > .5f), tempo);
    }

    auto* left = audio.getWritePointer (0);
    auto* right = audio.getNumChannels() > 1 ? audio.getWritePointer (1) : nullptr;
    Frame peak{};
    bool capture = !ready.load (std::memory_order_acquire);
    for (int i = 0; i < audio.getNumSamples(); ++i)
    {
        float a = levels[lo].getNextValue(), b = levels[hi].getNextValue();
        if (filterTick == 0)
        {
            b = jlimit (22.f, float (getSampleRate() * .47), b);
            lower.setCutoffFrequency (std::min (a, b * .98f));
            upper.setCutoffFrequency (b);
            alignLow.setCutoffFrequency (b);
        }
        filterTick = (filterTick + 1) % 16;
        Frame raw {left[i], right ? right[i] : left[i]};
        float scale = levels[input].getNextValue();
        Frame dry { raw[0]*scale, raw[1]*scale }, low{}, mid{}, high{};
        for (int c = 0; c < 2; ++c)
        {
            float rest;
            lower.processSample (c, dry[c], low[c], rest);
            upper.processSample (c, rest, mid[c], high[c]);
            // Match the second split's all-pass phase on the unsplit low branch.
            low[c] = alignLow.processSample (c,low[c]);
        }
        // Keep both paths warm for sample-continuous single/multi automation.
        auto full = engine[0].process (dry);
        auto l = engine[1].process (low), m = engine[2].process (mid), h = engine[3].process (high);
        float blend = levels[globalMix].getNextValue(), split = levels[multi].getNextValue();
        float volume = levels[output].getNextValue(), bypassMix = levels[off].getNextValue();
        Frame result;
        for (int c = 0; c < 2; ++c)
        {
            float ref = low[c] + mid[c] + high[c];
            float one = dry[c] + blend * (full[c] - dry[c]);
            float three = ref + blend * (l[c]+m[c]+h[c]-ref);
            float y = (one + split * (three-one)) * volume;
            result[c] = bypassMix == 1.f ? raw[c] : y + bypassMix * (raw[c]-y);
            peak[c] = std::max (peak[c],std::abs (result[c]));
        }
        if (capture)
        {
            scope[scopePos++] = (result[0]+result[1]) * .5f;
            if (scopePos == int (scope.size()))
            {
                scopePos = 0;
                ready.store (true, std::memory_order_release);
                capture = false;
            }
        }
        left[i] = right ? result[0] : .5f * (result[0] + result[1]);
        if (right) right[i] = result[1];
    }
    for (auto& band : engine) band.publish();
    for (int c = 0; c < 2; ++c) meter[c].store (peak[c]);
}

void Processor::getStateInformation (MemoryBlock& dest)
{
    auto tree = state.copyState();
    tree.setProperty ("preset", preset.load(), nullptr);
    if (auto xml = tree.createXml()) copyXmlToBinary (*xml, dest);
}

void Processor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data,size); xml && xml->hasTagName (state.state.getType()))
    {
        preset.store (jlimit (0, presets.size()-1, xml->getIntAttribute ("preset")));
        state.replaceState (ValueTree::fromXml (*xml));
    }
}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new lucid::Processor(); }
