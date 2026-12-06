#pragma once
// Outils communs : création de paramètres + petits composants d'interface.

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "Styles.h"

namespace RapStyle
{
    using APVTS = juce::AudioProcessorValueTreeState;

    // ------------------------------------------------------------ Création de paramètres
    inline void addFloat (APVTS::ParameterLayout& l, const char* id, const juce::String& name,
                          float lo, float hi, float def, float skew = 1.0f, float step = 0.001f)
    {
        l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name,
                                                            juce::NormalisableRange<float> (lo, hi, step, skew), def));
    }

    inline void addInt (APVTS::ParameterLayout& l, const char* id, const juce::String& name, int lo, int hi, int def)
    {
        l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { id, 1 }, name, lo, hi, def));
    }

    inline void addChoice (APVTS::ParameterLayout& l, const char* id, const juce::String& name,
                           const juce::StringArray& items, int def = 0)
    {
        l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, items, def));
    }

    inline void addBool (APVTS::ParameterLayout& l, const char* id, const juce::String& name, bool def)
    {
        l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def));
    }

    // Modifie un paramètre à partir de sa valeur réelle (pas normalisée).
    inline void setParam (APVTS& s, const char* id, float plainValue)
    {
        if (auto* p = s.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (plainValue));
    }

    // ------------------------------------------------------------ Interface
    struct Palette
    {
        static juce::Colour bgTop()    { return juce::Colour (0xff15151c); }
        static juce::Colour bgBottom() { return juce::Colour (0xff0b0b10); }
        static juce::Colour accent()   { return juce::Colour (0xffff8a1f); }
        static juce::Colour text()     { return juce::Colour (0xffe9e9ef); }
    };

    inline void applyLook (juce::LookAndFeel_V4& look)
    {
        look.setColour (juce::Slider::rotarySliderFillColourId,    Palette::accent());
        look.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff34343f));
        look.setColour (juce::Slider::thumbColourId,               Palette::text());
        look.setColour (juce::Slider::textBoxTextColourId,         Palette::text());
        look.setColour (juce::Slider::textBoxOutlineColourId,      juce::Colours::transparentBlack);
        look.setColour (juce::Label::textColourId,                 Palette::text());
        look.setColour (juce::ComboBox::backgroundColourId,        juce::Colour (0xff23232d));
        look.setColour (juce::ComboBox::textColourId,              Palette::text());
        look.setColour (juce::ComboBox::outlineColourId,           juce::Colour (0xff44444f));
        look.setColour (juce::ComboBox::arrowColourId,             Palette::accent());
        look.setColour (juce::PopupMenu::backgroundColourId,       juce::Colour (0xff1c1c24));
        look.setColour (juce::PopupMenu::textColourId,             Palette::text());
        look.setColour (juce::PopupMenu::highlightedBackgroundColourId, Palette::accent());
        look.setColour (juce::ToggleButton::textColourId,          Palette::text());
        look.setColour (juce::ToggleButton::tickColourId,          Palette::accent());
    }

    inline void paintBackground (juce::Graphics& g, juce::Rectangle<int> area)
    {
        g.setGradientFill (juce::ColourGradient (Palette::bgTop(), 0.f, 0.f, Palette::bgBottom(), 0.f, (float) area.getHeight(), false));
        g.fillAll();
    }

    class Knob : public juce::Component
    {
    public:
        Knob (APVTS& state, const juce::String& id, const juce::String& text)
        {
            slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 16);
            label.setText (text, juce::dontSendNotification);
            label.setJustificationType (juce::Justification::centred);
            addAndMakeVisible (slider);
            addAndMakeVisible (label);
            attachment = std::make_unique<APVTS::SliderAttachment> (state, id, slider);
        }

        void resized() override
        {
            auto r = getLocalBounds();
            label.setBounds (r.removeFromTop (18));
            slider.setBounds (r);
        }

    private:
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<APVTS::SliderAttachment> attachment;
    };

    class Combo : public juce::Component
    {
    public:
        Combo (APVTS& state, const juce::String& id, const juce::String& text)
        {
            label.setText (text, juce::dontSendNotification);
            label.setJustificationType (juce::Justification::centred);
            if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (state.getParameter (id)))
                box.addItemList (c->choices, 1);
            addAndMakeVisible (label);
            addAndMakeVisible (box);
            attachment = std::make_unique<APVTS::ComboBoxAttachment> (state, id, box);
        }

        void resized() override
        {
            auto r = getLocalBounds();
            label.setBounds (r.removeFromTop (18));
            box.setBounds (r.removeFromTop (26));
        }

    private:
        juce::Label label;
        juce::ComboBox box;
        std::unique_ptr<APVTS::ComboBoxAttachment> attachment;
    };

    class Toggle : public juce::Component
    {
    public:
        Toggle (APVTS& state, const juce::String& id, const juce::String& text)
        {
            button.setButtonText (text);
            addAndMakeVisible (button);
            attachment = std::make_unique<APVTS::ButtonAttachment> (state, id, button);
        }

        void resized() override { button.setBounds (getLocalBounds()); }

    private:
        juce::ToggleButton button;
        std::unique_ptr<APVTS::ButtonAttachment> attachment;
    };
}
