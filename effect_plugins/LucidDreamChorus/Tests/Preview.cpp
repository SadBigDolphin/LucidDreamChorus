#include "../Source/Processor.h"
#include <iostream>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc != 2) return 1;
    auto root = juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]);
    root.createDirectory();
    lucid::Processor p;
    p.setRateAndBufferSizeDetails (48000,512);
    p.prepareToPlay (48000,512);
    for (int preset : {0,1})
    {
        p.loadPreset (preset);
        auto editor = std::unique_ptr<juce::AudioProcessorEditor>(p.createEditor());
        juce::AudioBuffer<float> audio(2,512);
        juce::MidiBuffer midi;
        for (int n = 0; n < 180; ++n)
        {
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < 512; ++i)
                    audio.setSample(c,i,float(.26*std::sin((i+512*n)*.05)));
            p.processBlock (audio,midi);
            if (!std::isfinite(audio.getSample(0,511))) { std::cout << "NaN " << n << std::endl; return 2; }
            juce::Thread::sleep (35);
            juce::Timer::callPendingTimersSynchronously();
        }
        auto image = editor->createComponentSnapshot (editor->getLocalBounds());
        auto file = root.getChildFile (preset == 0 ? "Single.png" : "Multiband.png");
        juce::FileOutputStream stream(file);
        stream.setPosition (0); stream.truncate();
        if (!juce::PNGImageFormat().writeImageToStream(image,stream)) return 3;
    }
}
