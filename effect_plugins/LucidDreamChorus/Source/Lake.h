#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace lucid
{
// Cached at double resolution. The water samples a rippled reflection of the sky.
inline juce::Image paintLake()
{
    using namespace juce;
    constexpr int w = 2048, h = 440, horizon = 292;
    Image image (Image::RGB, w, h, true);
    Random rng (477);
    auto sq = [] (float a) { return a * a; };
    {
        Image::BitmapData pixels (image, Image::BitmapData::writeOnly);
        for (int i = 0; i < w; ++i)
        {
            float x = float (i) / w;
            float d = std::abs (x - .5f)*2.f;
            float noise = .92f + .08f * rng.nextFloat();
            float arc = 148.f - 87.f * std::sin (x*8.f + .8f) - 16.f * std::sin (x*28.f + .4f);
            float arc2 = 68.f + 120.f * std::sin (x*9.8f - 1.7f) + 24.f * std::cos (x*25.f);
            float fold = noise * (.72f + .16f * std::sin (x*117.f) + .1f * std::cos (x*187.f));
            for (int j = 0; j < horizon; ++j)
            {
                auto curtain = [j] (float y)
                {
                    float t = float(j)-y;
                    return std::exp (-std::abs(t) / (t < 0 ? 68.f : 12.f))
                           + .32f * std::exp (-std::abs(t)/5.f);
                };
                float t = float (j)/horizon;
                float a = curtain (arc) * fold * (.38f + .54f*d);
                float b = curtain (arc2) * fold;
                float halo = std::exp (-sq (d*4) - sq ((j-156.f)/138.f));
                float glow = sq(t)*(.65f + .35f*(1-d));
                auto byte = [] (float v) { return uint8 (jlimit (0,255,int (v))); };
                auto grain = rng.nextFloat() * 3;
                pixels.setPixelColour (i,j, Colour::fromRGB (
                    byte (6 + grain + 85*glow + 18*a + 71*b + 21*halo),
                    byte (15 + grain + 98*glow + 160*a + 37*b + 51*halo),
                    byte (39 + grain + 134*glow + 132*a + 112*b + 58*halo)));
            }
        }
    }
    {
        Graphics g (image);
        for (int i = 0; i < 960; ++i)
        {
            float x = rng.nextFloat()*w, y = rng.nextFloat()*246, r = .4f + 1.7f*rng.nextFloat();
            g.setColour (Colours::white.withAlpha (.18f + .72f*rng.nextFloat()));
            g.fillEllipse (x,y,r,r);
            if (i%47 == 0)
            {
                g.drawLine (x+1,y-4,x+1,y+6,.85f);
                g.drawLine (x-3,y+1,x+5,y+1,.85f);
            }
        }
        for (int l = 0; l < 5; ++l)
        {
            Path p;
            p.startNewSubPath (0,horizon);
            float rough = 0;
            for (int i = 0; i <= w; ++i)
            {
                float x = float(i)/w, d = std::abs (2*x-1);
                rough = rough * .973f + 3.6f * (rng.nextFloat()-.5f);
                float peaks = .62f + .25f*std::sin (23*x + l*1.8f) + .13f*std::cos (49*x + l*5.f)
                           + .09f*std::sin (x*91.f) + .04f*std::sin (x*181.f);
                float ridge = (1.f - .17f*l) * (23 + 147*d*peaks + rough);
                float y = horizon - std::max (0.f,ridge);
                p.lineTo (float (i),y);
                if (l == 4 && d > .43f && rng.nextFloat() < .2f)
                {
                    float size = (d-.43f) * rng.nextFloat() * 65;
                    p.lineTo (float(i),y-size);
                    p.lineTo (i+3.f,y);
                }
            }
            p.lineTo (w,horizon);
            p.closeSubPath();
            g.setColour (Colour (0xff3c5889).interpolatedWith (Colour (0xff08132a),l*.25f));
            g.fillPath (p);
        }
    }
    Image::BitmapData px (image,Image::BitmapData::readWrite);
    for (int j = horizon; j < h; ++j)
    {
        float t = (j-horizon)/float (h-horizon);
        float r = rng.nextFloat();
        for (int i = 0; i < w; ++i)
        {
            int y = jlimit (0,horizon-1,int (horizon - (j-horizon)*1.85f + r*11.f + 6.f*std::sin (.047f*i+j*1.6f)));
            int x = jlimit (0,w-1,int (i + (r-.5f)*70*t));
            auto c = px.getPixelColour (x,y).interpolatedWith (Colour (0xff071326),.32f + .56f*t);
            float shine = std::exp (-sq ((float(i)-w*.5f + 36.f*r)/(26.f+98.f*t)));
            px.setPixelColour (i,j,c.interpolatedWith (Colour (0xffa4edf9),shine*r*(1-t)*.54f));
        }
    }
    return image;
}
}
