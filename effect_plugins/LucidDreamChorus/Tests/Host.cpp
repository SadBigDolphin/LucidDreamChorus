#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <iostream>
#include <set>

using namespace juce;
static void check (bool ok, const String& msg)
{
    if (!ok) throw std::runtime_error (msg.toStdString());
}

static AudioBuffer<float> keys()
{
    constexpr int sr = 48000;
    const int chords[][5] {{50,57,61,64,66},{47,54,57,62,66},{43,50,57,59,66},{45,52,55,59,64}};
    AudioBuffer<float> audio (2, sr*9);
    audio.clear();
    for (int j = 0; j < 4; ++j)
        for (int k = 0; k < 5; ++k)
        {
            double hz = MidiMessage::getMidiNoteInHertz (chords[j][k]);
            int start = j * sr * 2 + k * 4200;
            for (int i = start; i < audio.getNumSamples(); ++i)
            {
                double t = double (i-start) / sr, phase = MathConstants<double>::twoPi * hz * t;
                double env = (1.-std::exp (-t*180)) * std::exp (-1.38*t-std::max (0.,t-1.75)*7);
                auto sample = float (.147 * env * (std::sin (phase + 1.3*std::exp(-5*t)*std::sin(phase*2.002))
                    + .26*std::sin (phase*2.001) + .08*std::sin (phase*3.01)));
                for (int ch = 0; ch < 2; ++ch) audio.addSample (ch,i,sample);
            }
        }
    audio.applyGainRamp (audio.getNumSamples()-9600,9600,1.f,0.f);
    return audio;
}

static void save (File f, const AudioBuffer<float>& audio)
{
    std::unique_ptr<OutputStream> stream = f.createOutputStream();
    check (stream && stream->setPosition (0), "File creation failed");
    static_cast<FileOutputStream*> (stream.get())->truncate();
    auto writer = WavAudioFormat().createWriterFor (stream, AudioFormatWriterOptions()
                            .withSampleRate (48000).withNumChannels (2).withBitsPerSample (24));
    check (writer && writer->writeFromAudioSampleBuffer (audio,0,audio.getNumSamples()), "WAV failed");
}

int main (int argc, char** argv)
try
{
    ScopedJuceInitialiser_GUI gui;
    check (argc == 3, "Pass bundle and output directory");
    File out = File::getCurrentWorkingDirectory().getChildFile (argv[2]);
    check (out.createDirectory().wasOk(), "Output dir");
    VST3PluginFormat format;
    OwnedArray<PluginDescription> found;
    format.findAllTypesForFile (found, File::getCurrentWorkingDirectory().getChildFile (argv[1]).getFullPathName());
    check (found.size() == 1, "Scan failed");
    auto& desc = *found[0];
    std::cout << desc.name << " / " << desc.manufacturerName << " / " << desc.version << std::endl;
    check (desc.manufacturerName == "Melancholy Dolphin" && desc.name == "Lucid Dream Chorus", "Identity");
    String error;
    auto plugin = format.createInstanceFromDescription (desc,48000,512,error);
    check (plugin != nullptr, error);
    auto& p = *plugin;
    auto param = [&] (String name) -> AudioProcessorParameter*
    {
        for (auto* q : p.getParameters()) if (q->getName (128) == name) return q;
        throw std::runtime_error ("Missing " + name.toStdString());
    };
    auto set = [&] (String name, float value) { param(name)->setValueNotifyingHost (value); };
    auto render = [&] (AudioBuffer<float>& data, int block, int sr)
    {
        p.setPlayConfigDetails (data.getNumChannels(),data.getNumChannels(),sr,block);
        p.prepareToPlay (sr,block);
        MidiBuffer midi;
        for (int i = 0; i < data.getNumSamples(); i += block)
        {
            AudioBuffer<float> part (data.getArrayOfWritePointers(),data.getNumChannels(),i,
                                     jmin (block,data.getNumSamples()-i));
            p.processBlock (part,midi);
        }
        for (int c = 0; c < data.getNumChannels(); ++c)
            for (int i = 0; i < data.getNumSamples(); ++i)
                if (!std::isfinite (data.getSample(c,i)) || std::abs (data.getSample(c,i)) >= 4.f)
                {
                    std::cerr << "sample " << i << " value " << data.getSample(c,i) << " ch " << c << " sr " << sr << std::endl;
                    for (auto* q : p.getParameters()) std::cerr << q->getName(64) << " " << q->getCurrentValueAsText() << "  ";
                    throw std::runtime_error ("Invalid sample");
                }
        p.releaseResources();
    };
    AudioBuffer<float> original = keys();
    save (out.getChildFile ("01 Dry.wav"),original);
    auto wet = original;
    render (wet, 257, 48000);
    save (out.getChildFile ("02 Moonlit Glass.wav"),wet);
    wet.addFrom (0,0,original,0,0,wet.getNumSamples(),-1);
    check (wet.getRMSLevel (0,0,wet.getNumSamples()) > .001f, "No chorus");
    set ("Multiband",1);
    set ("Dream",.42f);
    set ("Low Mix",.06f);
    set ("Mid Mix",.42f);
    set ("High Mix",.57f);
    set ("Low Rate", param("Low Rate")->getValueForText("0.15"));
    set ("Mid Rate", param("Mid Rate")->getValueForText("0.42"));
    set ("High Rate", param("High Rate")->getValueForText("0.26"));
    auto number = [&] (String name, String val) { set (name, param(name)->getValueForText (val)); };
    number ("Low Delay","18"); number ("Mid Delay","13"); number ("High Delay","21");
    number ("Low Width","58"); number ("Mid Width","125"); number ("High Width","138");
    set ("Low Depth",.14f); set ("Mid Depth",.46f); set ("High Depth",.34f);
    wet = original;
    render (wet,512,48000);
    save (out.getChildFile ("03 Northern Lights.wav"), wet);
    MemoryBlock state;
    p.getStateInformation (state);
    set ("Mid Mix",.94f);
    wet = original;
    render (wet,256,48000);
    p.setStateInformation (state.getData(),int (state.getSize()));
    check (std::abs (param ("Mid Mix")->getValue()-.42f) < .002f, "Recall");
    std::cout << "Audio render and parameter recall passed" << std::endl;
    for (int sr : {44100,48000,96000,192000})
    {
        set ("Global Mix",0);
        AudioBuffer<float> impulse (2,8192);
        impulse.clear();
        impulse.setSample (0,0,1);
        render (impulse,127,sr);
        double energy = 0;
        for (int i = 0; i < 8192; ++i) energy += std::pow (impulse.getSample (0,i),2);
        for (double hz : {50., 200., 1000., 4000., 12000., 18000.})
        {
            double x = 0, y = 0;
            for (int i = 0; i < 8192; ++i)
            {
                double t = MathConstants<double>::twoPi * i * hz / sr;
                x += impulse.getSample (0,i) * std::cos (t);
                y += impulse.getSample (0,i) * std::sin (t);
            }
            check (std::abs (std::hypot (x,y) - 1.) < .001, "Crossover response");
        }
        std::cout << sr << " LR4 impulse energy " << energy << std::endl;
        check (std::abs (energy - 1.) < .0001 && impulse.getMagnitude (1,0,8192) < .0001f, "Crossover");
        set ("Global Mix",1);
        set ("Multiband",0);
        std::set<int> signatures;
        for (int mode = 0; mode < 6; ++mode)
        {
            set ("Full Algorithm",mode / 5.f);
            AudioBuffer<float> part (2,8317);
            for (int c = 0; c < 2; ++c) part.copyFrom (c,0,original,c,0,8317);
            render (part, mode == 0 ? 1 : 64, sr);
            signatures.insert (int (part.getSample(0,7901)*1e7));
        }
        check (signatures.size() == 6, "Modes not distinct");
        set ("Multiband",1);
    }
    set ("Power Off",1);
    wet = original;
    render (wet,512,48000);
    for (int ch = 0; ch < 2; ++ch)
        check (std::memcmp (wet.getReadPointer(ch),original.getReadPointer(ch),sizeof(float)*wet.getNumSamples()) == 0, "Bypass");
    set ("Power Off",0);
    AudioBuffer<float> mono (1,8192);
    mono.copyFrom (0,0,original,0,0,8192);
    render (mono,32,44100);
    check (mono.getMagnitude (0,8192) > .01f && p.getTotalNumInputChannels() == 1,"Mono");
    p.setPlayConfigDetails (2,2,48000,512);
    p.prepareToPlay (48000,512);
    AudioBuffer<float> block (2,257);
    MidiBuffer midi;
    double peak = 0;
    for (int n = 0; n < 6000; ++n)
    {
        if (n % 7 == 0)
        {
            set ("Multiband",float ((n/7)%2));
            set ("Dream",float (n%13)/12);
            set ("Low Split",float(n%17)/16);
            set ("High Split",float(n%23)/22);
            for (String band : {"Full ", "Low ", "Mid ", "High "})
            {
                set (band+"Algorithm",float (n%6)/5);
                set (band+"Voices",float (n%8)/7);
                set (band+"Delay",float (n%19)/18);
                set (band+"Rate",float (n%11)/10);
                set (band+"Feedback",float ((n/490)%2));
                set (band+"Depth",1);
                set (band+"Width",1);
                set (band+"Mix",1);
            }
        }
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 257; ++i)
                block.setSample (c,i,float(.13 * std::sin (.051*(257*n+i)+c*.1)));
        p.processBlock (block,midi);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 257; ++i)
            {
                auto s = block.getSample (c,i);
                if (!std::isfinite (s)) throw std::runtime_error ("Automation produced non-finite audio");
                peak = std::max (peak,std::abs(double(s)));
            }
    }
    std::cout << "Automation stress peak " << peak << std::endl;
    check (peak < 10., "Excessive output");
    p.setStateInformation (state.getData(),int (state.getSize()));
    {
        std::unique_ptr<AudioProcessorEditor> editor (p.createEditorIfNeeded());
        check (editor && editor->getWidth() > 400, "Editor");
        std::cout << "VST3 editor " << editor->getWidth() << " x " << editor->getHeight() << std::endl;
    }
    p.releaseResources();
    std::cout << "All checks passed" << std::endl;
    return 0;
}
catch (const std::exception& e)
{
    std::cerr << "FAILED: " << e.what() << std::endl;
    return 1;
}
