#include "Processor.h"
#include "Lake.h"

namespace lucid
{
using namespace juce;
namespace
{
const Colour paper (0xffeff6ff), dim (0xff94abc6), mint (0xff68eed7), bg (0xff0a1120), border (0xff24344d);
const Colour accents[] { mint, Colour(0xff78cbff), mint, Colour(0xffc0a4ff) };
using Rect = Rectangle<float>;
using Attach = AudioProcessorValueTreeState::SliderAttachment;

void label (Graphics& g, String text, Rect area, float size, Colour colourToUse, bool bold = false,
            Justification align = Justification::centred, float space = 0)
{
    g.setColour (colourToUse);
    g.setFont (Font (FontOptions ("Segoe UI",size,bold ? Font::bold : Font::plain)).withExtraKerningFactor (space));
    g.drawText (text, area,align,false);
}

void stroke (Graphics& g, float x, float y, float radius, float from, float to, float thickness, Colour col)
{
    Path path;
    path.addCentredArc (x,y,radius,radius,0,from,to,true);
    g.setColour (col);
    g.strokePath (path,PathStrokeType (thickness,PathStrokeType::curved,PathStrokeType::rounded));
}

struct Button : TextButton
{
    Colour ink = mint;
    bool selected = false, flat = false;
    void paintButton (Graphics& g, bool over, bool down) override
    {
        auto area = getLocalBounds().toFloat().reduced (.6f);
        bool on = selected || getToggleState();
        float alpha = isEnabled() ? 1.f : .33f;
        if (!flat || on || over)
        {
            g.setColour (on ? ink.withAlpha (down ? .27f : .13f) : Colour (over ? 0xff233451 : 0xff111c2e));
            g.fillRoundedRectangle (area,6);
            g.setColour (on ? ink.withAlpha (.52f) : border);
            g.drawRoundedRectangle (area,6,1);
        }
        label (g,getButtonText(),area,14.5f,(on ? ink : over ? paper : Colour(0xffbdcde2)).withMultipliedAlpha(alpha),true);
    }
};

struct Dial : Slider
{
    String suffix;
    Colour ink = mint;
    bool moon = false;
    int decimals = 0;
    std::unique_ptr<Attach> link;
    Dial()
    {
        setSliderStyle (RotaryHorizontalVerticalDrag);
        setTextBoxStyle (NoTextBox,false,0,0);
        setMouseDragSensitivity (205);
    }

    void bind (Processor& p, String key, String caption, String unit, int digits)
    {
        link.reset();
        setName (caption);
        decimals = digits;
        suffix = unit;
        link = std::make_unique<Attach> (p.state,key,*this);
        setTooltip (caption + "   /   Drag or scroll. Double-click to reset.");
    }

    void paint (Graphics& g) override
    {
        auto area = getLocalBounds().toFloat();
        float x = area.getCentreX(), y = moon ? 64.f : area.getCentreY() - 1;
        float r = moon ? 51.f : std::min (area.getWidth()*.335f, (area.getHeight()-43)*.445f);
        float val = float (valueToProportionOfLength (getValue()));
        float from = -2.38f, to = 2.38f;
        float angle = from + (to-from)*val;
        float zero = getMinimum() < 0 ? 0.f : from;
        float alpha = isEnabled() ? 1.f : .35f;
        auto tint = ink.withMultipliedAlpha (alpha);
        if (moon)
        {
            g.setGradientFill (ColourGradient (mint.withAlpha(.54f),x,y,mint.withAlpha(0.f),x+82,y,true));
            g.fillEllipse (x-82,y-82,164,164);
            g.setGradientFill (ColourGradient (Colour(0xffffffff),x-13,y-22,Colour(0xff92d5ef),x+32,y+42,true));
            g.fillEllipse (x-40,y-40,80,80);
            g.setColour (Colours::white.withAlpha (.86f));
            g.drawEllipse (x-40,y-40,80,80,1);
            Random rand (841);
            g.setColour (Colour (0x0b427dad));
            for (int i = 0; i < 170; ++i)
            {
                float a = rand.nextFloat()*6.283f, d = rand.nextFloat()*30.f;
                float rad = rand.nextFloat()*8;
                g.fillEllipse (x+std::sin(a)*d-rad, y-std::cos(a)*d-rad, rad*2,rad*2);
            }
            label (g,"DREAM",{0,y-19,area.getWidth(),20},13,Colour(0xff1d4160),true,Justification::centred,.12f);
            label (g,String(getValue(),0)+"%",{0,y-3,area.getWidth(),27},22,Colour(0xff0e2b4b),true);
        }
        else
        {
            label (g,getName().toUpperCase(),area.withHeight(18),13.2f,paper.withAlpha(alpha),true,Justification::centred,.065f);
            label (g,String (getValue(), decimals) + suffix, area.withTop (area.getBottom()-20),14.8f,tint,true);
            float inner = r-5.f;
            g.setColour (Colour (0x66000000));
            g.fillEllipse (x-inner-1,y-inner+2,2*inner+2,2*inner+2);
            g.setGradientFill (ColourGradient (Colour(0xff30405a),x,y-inner,Colour(0xff111a2b),x,y+inner,false));
            g.fillEllipse (x-inner,y-inner,inner*2,inner*2);
            g.setColour (Colour (0xff44546b));
            g.drawEllipse (x-inner,y-inner,inner*2,inner*2,.85f);
            g.setColour (paper.withAlpha(alpha));
            g.drawLine (x+(inner-10)*std::sin(angle),y-(inner-10)*std::cos(angle),
                        x+(inner-3)*std::sin(angle),y-(inner-3)*std::cos(angle),2.4f);
        }
        stroke (g,x,y,r,from,to,moon ? 3.f : 3.2f,moon ? Colour(0x77e9fbff) : Colour(0xff293950));
        stroke (g,x,y,r,zero,angle,7,tint.withAlpha(.09f));
        stroke (g,x,y,r,zero,angle,isMouseOverOrDragging() ? 4.f : 3.f,tint);
        if (moon)
        {
            g.setColour (paper);
            g.fillEllipse (x+r*std::sin(angle)-4,y-r*std::cos(angle)-4,8,8);
            for (int i = 0; i <= 48; ++i)
            {
                float a = from + i*(to-from)/48;
                float d = i%6 == 0 ? 63.f : 60.f;
                g.drawLine (x+57*std::sin(a),y-57*std::cos(a),x+d*std::sin(a),y-d*std::cos(a),1);
            }
        }
    }
};

class Editor final : public AudioProcessorEditor, private Timer
{
    Processor& p;
    Image lake = paintLake();
    TooltipWindow tips {this,650};
    Button single, multiBand, power, previous, presetName, next, exchange, copyAB;
    Button band[3], switches[3][3], modesBtn[6], advanced, copy, paste, link;
    Button wave, tempo;
    Dial dials[15], moon, in, out, master;
    MemoryBlock states[2];
    Values clipboard{};
    bool haveCopy = false, isB = false, extra = false, linked = false;
    int selected = -1, focusBand = 2, dragSplit = -1;
    float amplitude[2]{}, spectrum[512]{}, tracks[8][164]{};
    dsp::FFT fft {10};
    std::array<float,2048> data{};
    int frame = 0;

    void button (Button& b, String title, int x, int y, int w, int h, std::function<void()> fn)
    {
        b.setButtonText (title);
        b.setBounds (x,y,w,h);
        addAndMakeVisible (b);
        b.onClick = std::move (fn);
    }
    void choose (Button& b, const StringArray& items, int current, std::function<void(int)> chosen)
    {
        PopupMenu menu;
        for (int i = 0; i < items.size(); ++i) menu.addItem (i+1,items[i],true,i == current);
        menu.showMenuAsync (PopupMenu::Options().withTargetComponent (&b).withMinimumWidth (b.getWidth()),
            [safe = Component::SafePointer<Editor>(this),chosen] (int i) { if (safe != nullptr && i) chosen(i-1); });
    }
    void edit (int i, float v)
    {
        for (int b = 0; b < 4; ++b)
            if (b == selected || (linked && selected > 0 && b > 0)) p.setValue (id(b,i),v);
    }

    void refresh()
    {
        bool multiOn = p.global(multi) > .5f;
        int b = multiOn ? focusBand : 0;
        auto ink = accents[b];
        if (b != selected)
        {
            selected = b;
            for (int i = rate; i <= drive; ++i)
            {
                auto& knob = dials[i];
                String unit = i == rate ? " Hz" : i == delay ? " ms" : i == gain ? " dB" : i == phase ? " deg" : i == voices ? "" : "%";
                knob.ink = ink;
                knob.bind (p,id(b,i),i == mix ? "Band Mix" : names[i],unit,
                           i == rate ? 2 : (i == delay || i == gain ? 1 : 0));
            }
            for (auto& trace : tracks) std::fill (std::begin(trace),std::end(trace),0.f);
        }
        auto toggle = [] (Button& c, bool state)
        {
            if (c.selected != state) { c.selected = state; c.repaint(); }
        };
        toggle (single,!multiOn);
        toggle (multiBand,multiOn);
        toggle (advanced,extra);
        toggle (link,linked && multiOn);
        toggle (power,p.global(off) < .5f);
        power.setButtonText (power.selected ? "ON" : "OFF");
        link.setEnabled (multiOn);
        paste.setEnabled (haveCopy);
        for (int i = 0; i < 3; ++i)
        {
            band[i].setVisible (multiOn);
            band[i].setButtonText (bands[i+1].toUpperCase() + "   /   " + modes[int (p.value(i+1,algorithm))]);
            toggle (band[i],i+1 == b);
            for (int j = 0; j < 3; ++j)
            {
                switches[i][j].setVisible (multiOn);
                toggle (switches[i][j],p.value(i+1,solo+j) > .5f);
            }
        }
        for (int i = 0; i < 6; ++i)
        {
            modesBtn[i].ink = ink;
            toggle (modesBtn[i],int (p.value (b,algorithm)) == i);
        }
        for (int i = rate; i <= drive; ++i) dials[i].setVisible (extra == (i >= drift));
        wave.setVisible (extra);
        tempo.setVisible (extra);
        dials[rate].setEnabled (p.value(b,sync) == 0);
        wave.setButtonText ("Wave   /   " + p.state.getParameter(id(b,shape))->getCurrentValueAsText());
        tempo.setButtonText ("Sync   /   " + p.state.getParameter(id(b,sync))->getCurrentValueAsText());
        int currentPreset = p.preset.load();
        presetName.setButtonText (String (currentPreset+1).paddedLeft ('0',2) + "    " + presets[currentPreset] + "    v");
        exchange.setButtonText (isB ? "B" : "A");
        copyAB.setButtonText (isB ? "B > A" : "A > B");
    }
    void load (int i) { p.loadPreset ((i + presets.size())%presets.size()); refresh(); repaint(); }
    void timerCallback() override
    {
        refresh();
        frame = (frame+1) % 1000000;
        for (int c = 0; c < 2; ++c)
            amplitude[c] = std::max (amplitude[c]*.86f,p.meter[c].load());
        if (p.ready.load (std::memory_order_acquire))
        {
            for (int j = 0; j < 1024; ++j)
                data[j] = p.scope[j] * (.5f - .5f * std::cos (j*.006135923f));
            p.ready.store (false,std::memory_order_release);
            fft.performFrequencyOnlyForwardTransform (data.data(),true);
            for (int j = 0; j < 512; ++j)
                spectrum[j] = std::max (spectrum[j]*.88f,jlimit (0.f,1.f,1.f+Decibels::gainToDecibels (data[j]/256.f)/70.f));
        }
        for (int v = 0; v < 8; ++v)
        {
            auto& row = tracks[v];
            std::move (row+1,row+164,row);
            row[163] = p.engine[selected].trajectory[v].load();
        }
        repaint (0,64,1024,274);
        repaint (0,547,1024,111);
    }
    float splitX (int i) const
    {
        float highHz = std::max (22.f,p.global(hi));
        float hz = i == lo ? std::min (p.global(lo), highHz*.98f) : highHz;
        return 24.f + 976.f * std::log (hz/20.f)/std::log (1000.f);
    }
    int hit (Point<float> pos) const
    {
        if (selected <= 0 || pos.y < 64 || pos.y > 283) return -1;
        for (int i : {lo,hi}) if (std::abs (pos.x-splitX(i)) < 16) return i;
        return -1;
    }
    void mouseMove (const MouseEvent& e) override
    {
        setMouseCursor (hit(e.position) < 0 ? MouseCursor::NormalCursor : MouseCursor::LeftRightResizeCursor);
    }
    void mouseDown (const MouseEvent& e) override
    {
        dragSplit = hit (e.position);
        if (dragSplit >= 0) p.state.getParameter(globals[dragSplit])->beginChangeGesture();
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (dragSplit < 0) return;
        float hz = 20.f * std::pow (1000.f,(e.position.x-24)/976);
        hz = dragSplit == lo ? std::min (hz,p.global(hi)*.73f) : std::max (hz,p.global(lo)*1.37f);
        auto* param = p.state.getParameter (globals[dragSplit]);
        param->setValueNotifyingHost (param->convertTo0to1 (hz));
        repaint();
    }
    void mouseUp (const MouseEvent&) override
    {
        if (dragSplit >= 0) p.state.getParameter(globals[dragSplit])->endChangeGesture();
        dragSplit = -1;
    }

public:
    explicit Editor (Processor& proc) : AudioProcessorEditor (proc), p(proc)
    {
        setOpaque (true);
        setSize (1024,662);
        button (previous,"<",315,16,30,32,[this] { load (p.preset.load()-1); });
        button (presetName,"",348,16,196,32,[this] { choose (presetName,presets,p.preset.load(),[this] (int i) { load(i); }); });
        button (next,">",547,16,30,32,[this] { load (p.preset.load()+1); });
        button (exchange,"A",594,16,34,32,[this]
        {
            p.getStateInformation (states[isB]);
            isB = !isB;
            auto& state = states[isB];
            if (state.getSize()) p.setStateInformation (state.getData(),int(state.getSize()));
            refresh(); repaint();
        });
        exchange.selected = true;
        exchange.setTooltip ("Switch between snapshots A and B");
        button (copyAB,"A > B",630,16,54,32,[this]{ p.getStateInformation (states[!isB]); });
        copyAB.setTooltip ("Copy current settings to the other snapshot");
        button (single,"Single",727,16,74,32,[this]{ p.setValue (globals[multi],0); refresh(); repaint(); });
        button (multiBand,"Multiband",805,16,102,32,[this]{ p.setValue (globals[multi],1); refresh(); repaint(); });
        button (power,"ON",933,16,65,32,[this]{ p.setValue (globals[off],1.f-p.global(off)); refresh(); });
        power.setTooltip ("Global bypass");
        for (int i = 0; i < 3; ++i)
        {
            int x = 24+i*331;
            button (band[i],"",x,295,203,32,[this,i]{ focusBand = i+1; refresh(); repaint(); });
            band[i].ink = accents[i+1];
            for (int j = 0; j < 3; ++j)
            {
                auto& btn = switches[i][j];
                int k = solo+j;
                button (btn,names[k].substring(0,1),x+207+j*36,295,32,32,[this,i,k] {
                    p.setValue (id(i+1,k),1.f-p.value(i+1,k)); refresh();
                });
                btn.ink = j == 0 ? Colour(0xffffcd75) : j == 1 ? Colour(0xfff08e9a) : dim;
                btn.setTooltip (bands[i+1]+"  /  "+names[k]);
            }
        }
        for (int i = 0; i < 6; ++i)
        {
            button (modesBtn[i],modes[i],24+i*130,352,124,34,[this,i] {
                edit (algorithm,float(i)); edit (voices,float(defaults[i])); refresh();
            });
        }
        button (advanced,"Advanced",848,352,150,34,[this] { extra = !extra; refresh(); repaint(); });
        button (copy,"Copy",412,555,64,28,[this] {
            for (int i = 0; i < solo; ++i) clipboard[i] = p.value(selected,i);
            haveCopy = true; refresh();
        });
        button (paste,"Paste",480,555,64,28,[this] {
            for (int i = 0; i < solo; ++i) edit (i,clipboard[i]);
            refresh();
        });
        button (link,"Link bands",412,590,132,31,[this] { linked = !linked; refresh(); });
        link.setTooltip ("Apply edits to all three bands");
        button (wave,"",640,425,157,44,[this] {
            choose (wave,{"Sine","Triangle","Soft Square"},int(p.value(selected,shape)),[this](int i){ edit(shape,float(i)); });
        });
        button (tempo,"",816,425,170,44,[this] {
            choose (tempo,{"Free","1/8","1/4","1/2","1 bar","2 bars","4 bars"},int(p.value(selected,sync)),[this](int i){ edit(sync,float(i)); });
        });
        for (int i = rate; i <= drive; ++i)
        {
            auto& knob = dials[i];
            addAndMakeVisible (knob);
            knob.setBounds (i < drift ? 23+109*(i-rate) : 29+120*(i-drift),404,105,111);
            knob.onValueChange = [this,i]
            {
                if (linked && selected > 0 && dials[i].isMouseButtonDown())
                    for (int j = 1; j <= 3; ++j)
                        if (j != selected) p.setValue (id(j,i),float(dials[i].getValue()));
            };
        }
        for (auto* k : { &in,&out,&master,&moon }) addAndMakeVisible (k);
        moon.moon = true;
        moon.bind (p,globals[dream],"Dream","%",0);
        moon.setBounds (435,92,154,130);
        in.bind (p,globals[input],"Input"," dB",1);
        out.bind (p,globals[output],"Output"," dB",1);
        master.bind (p,globals[globalMix],"Global Mix","%",0);
        in.setBounds (582,542,104,100);
        master.setBounds (692,542,108,100);
        out.setBounds (806,542,104,100);
        refresh();
        startTimerHz (30);
    }
    ~Editor() override { stopTimer(); }

    void paint (Graphics& g) override
    {
        g.fillAll (bg);
        auto ink = accents[selected];
        if (g.clipRegionIntersects ({0,0,1024,64}))
        {
            stroke (g,42,30,16,-.92f,3.98f,1.6f,mint);
            stroke (g,42,33,11,-1.25f,1.85f,1.5f,mint);
            g.setColour (paper);
            g.fillEllipse (30,21,4,4);
            label (g,"Lucid Dream",{72,6,170,32},26,paper,true,Justification::centredLeft);
            label (g,"CHORUS",{219,12,88,25},12,mint,true,Justification::centredLeft,.16f);
            label (g,"MELANCHOLY DOLPHIN",{74,34,230,20},11.7f,dim,true,Justification::centredLeft,.19f);
        }
        if (g.clipRegionIntersects ({0,64,1024,220}))
        {
            g.drawImage (lake,Rect(0,64,1024,220));
            float energy = jmin (1.f,amplitude[0]+amplitude[1]);
            for (int n = 0; n < 3; ++n)
            {
                Path arc;
                float v = tracks[n][163] * .13f;
                for (int j = 0; j <= 160; ++j)
                {
                    float x = j/160.f;
                    float y = 138 - 43.5f*std::sin (8*x+.8f) - 8*std::sin(28*x+.4f)
                              + 4*std::sin (17*x+frame*.021f+v+n*.68f)+n*2;
                    if (j==0) arc.startNewSubPath (0,y); else arc.lineTo (1024*x,y);
                }
                g.setColour (mint.withAlpha (.10f+energy*.24f));
                g.strokePath (arc,PathStrokeType (1.15f));
            }
            for (int j = 0; j < 15; ++j)
            {
                float y = 215 + std::fmod (frame*.33f + j*5.f,70.f);
                float w = (y-210)*(.22f + energy*.5f);
                float x = 512+22*std::sin (j*17.f+frame*.012f);
                g.setColour (paper.withAlpha ((284-y)*.004f));
                g.drawLine (x-w,y,x+w,y,1.2f);
            }
            Path graph;
            graph.startNewSubPath (24,284);
            double sr = std::max (8000.,p.getSampleRate());
            for (int j = 0; j <= 488; ++j)
            {
                auto hz = 20*std::pow (1000.,j/488.);
                float bin = jlimit (1.f,510.f,float (hz*1024/sr));
                int k = int(bin);
                float v = spectrum[k]+(bin-k)*(spectrum[k+1]-spectrum[k]);
                graph.lineTo (24.f+2*j,283.5f-v*68.f);
            }
            graph.lineTo (1000,284);
            g.setColour (ink.withAlpha (.13f)); g.fillPath (graph);
            g.setColour (ink.withAlpha (.57f)); g.strokePath (graph,PathStrokeType (1.15f));
            if (selected)
            {
                for (int i : {lo,hi})
                {
                    float x = splitX(i);
                    g.setColour (paper.withAlpha (.64f));
                    g.drawVerticalLine (int(x),64,284);
                    g.setColour (bg.withAlpha (.93f));
                    g.fillRoundedRectangle (jlimit(1.f,941.f,x-41),243,82,25,5);
                    float hz = 20.f*std::pow(1000.f,(x-24)/976);
                    label (g,hz < 1000 ? String(hz,0)+" Hz" : String(hz*.001f,2)+" kHz",
                           {jlimit(1.f,941.f,x-41),243,82,25},14,paper,true);
                    g.setColour (mint); g.fillEllipse (x-4,226,8,8);
                }
            }
        }
        g.setColour (border);
        for (int y : {64,284,338,531}) g.drawHorizontalLine (y,0,1024);
        if (selected == 0)
        {
            label (g,"FULL RANGE",{26,292,135,37},14,mint,true,Justification::centredLeft,.12f);
            label (g,"20 Hz",{358,292,100,37},14,dim);
            g.setColour (border); g.drawHorizontalLine (311,447,572);
            label (g,"20 kHz",{564,292,104,37},14,dim);
            label (g,modes[int(p.value(0,algorithm))].toUpperCase()+"    /    "+String(int(p.value(0,voices)))+(p.value(0,voices)==1 ? " VOICE" : " VOICES"),
                   {750,292,245,37},13,dim,true,Justification::centredRight,.1f);
        }
        label (g,"MODULATION",{28,539,165,23},12.8f,dim,true,Justification::centredLeft,.1f);
        label (g,bands[selected].toUpperCase(),{257,539,106,23},12.8f,ink,true,Justification::centredRight,.1f);
        g.setColour (Colour (0xff0e192b)); g.fillRoundedRectangle (25,567,342,72,6);
        for (int j = 0; j < 4; ++j)
        {
            g.setColour (border.withAlpha (.72f));
            g.drawHorizontalLine (579+j*16,32,360);
        }
        float base = p.value(selected,delay);
        for (int v = 0; v < 8; ++v)
        {
            Path line;
            bool begun = false;
            for (int x = 0; x < 164; ++x)
            {
                if (tracks[v][x] == 0) { begun = false; continue; }
                float y = 603 - 30*std::tanh ((tracks[v][x]-base)/4.6f);
                if (!begun) line.startNewSubPath (33.f+2*x,y);
                else line.lineTo (33.f+2*x,y);
                begun = true;
            }
            g.setColour (ink.interpolatedWith (Colour(0xffb79aff),v/7.f));
            g.strokePath (line,PathStrokeType (1.45f));
        }
        for (int i = 0; i < 2; ++i)
        {
            float x = 939.f + i*32;
            float db = Decibels::gainToDecibels (amplitude[i],-60.f);
            for (int j = 0; j < 21; ++j)
            {
                g.setColour (j <= (db+60)*.32f ? (j > 18 ? Colour(0xfff69a96) : mint) : border);
                g.fillRoundedRectangle (x,619.f-3.45f*j,18,2.3f,1.f);
            }
            label (g,i==0 ? "L" : "R",{x-3,624,24,18},12,dim,true);
        }
    }
};
}
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
}
