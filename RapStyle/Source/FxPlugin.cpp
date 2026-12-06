// RapStyle FX : effet audio. Tu choisis un style, il règle toute une chaîne d'effets
// (pitch, filtres, saturation, lo-fi, chorus, largeur, delay, reverb, pompage, limiteur).
// Tous les réglages restent modifiables à la main après le choix du style.

#include "Common.h"

using namespace RapStyle;

namespace
{
    // Pitch shifter granulaire simple (deux têtes de lecture + fondu de Hann).
    struct PitchShifter
    {
        static constexpr int N = 16384;
        std::vector<float> buf;
        int   w = 0;
        float phase = 0.f;
        float grain = 2400.f;

        void prepare (double sr)
        {
            buf.assign ((size_t) N, 0.f);
            w = 0;
            phase = 0.f;
            grain = (float) juce::jlimit (512.0, (double) (N / 2 - 8), 0.06 * sr);
        }

        inline float readAt (float delay) const
        {
            float pos = (float) w - delay;
            if (pos < 0.f) pos += (float) N;
            const int   i0 = (int) pos;
            const float f  = pos - (float) i0;
            const int   a  = i0 & (N - 1);
            const int   b  = (i0 + 1) & (N - 1);
            return buf[(size_t) a] * (1.f - f) + buf[(size_t) b] * f;
        }

        inline float process (float x, float ratio)
        {
            buf[(size_t) w] = x;

            phase += (1.f - ratio) / grain;
            phase -= std::floor (phase);
            float p2 = phase + 0.5f;
            p2 -= std::floor (p2);

            const float twoPi = juce::MathConstants<float>::twoPi;
            const float g1 = 0.5f - 0.5f * std::cos (twoPi * phase);
            const float g2 = 0.5f - 0.5f * std::cos (twoPi * p2);
            const float y  = g1 * readAt (phase * grain) + g2 * readAt (p2 * grain);

            w = (w + 1) & (N - 1);
            return y;
        }
    };

    APVTS::ParameterLayout makeLayout()
    {
        APVTS::ParameterLayout l;
        addChoice (l, "style",      "Style", styleNames(), 0);
        addFloat  (l, "pitch",      "Pitch (demi-tons)", -12.f, 12.f, 0.f, 1.f, 0.01f);
        addFloat  (l, "reverb",     "Reverb",            0.f, 1.f, 0.f);
        addFloat  (l, "reverbSize", "Taille reverb",     0.f, 1.f, 0.5f);
        addFloat  (l, "delay",      "Delay",             0.f, 1.f, 0.f);
        addFloat  (l, "delayFb",    "Feedback delay",    0.f, 0.9f, 0.3f);
        addChoice (l, "delayDiv",   "Division delay",    delayDivNames(), 1);
        addFloat  (l, "drive",      "Saturation",        0.f, 1.f, 0.f);
        addFloat  (l, "lofi",       "Lo-fi",             0.f, 1.f, 0.f);
        addFloat  (l, "lowpass",    "Filtre passe-bas",  200.f, 20000.f, 20000.f, 0.3f, 1.f);
        addFloat  (l, "highpass",   "Filtre passe-haut", 20.f, 1000.f, 20.f, 0.4f, 1.f);
        addFloat  (l, "bass",       "Graves (dB)",       -12.f, 12.f, 0.f, 1.f, 0.1f);
        addFloat  (l, "air",        "Aigus / air (dB)",  -12.f, 12.f, 0.f, 1.f, 0.1f);
        addFloat  (l, "width",      "Largeur stéréo",    0.f, 2.f, 1.f);
        addFloat  (l, "pump",       "Pompage (sidechain)", 0.f, 1.f, 0.f);
        addFloat  (l, "chorus",     "Chorus",            0.f, 1.f, 0.f);
        addFloat  (l, "mix",        "Mix dry/wet",       0.f, 1.f, 1.f);
        addFloat  (l, "output",     "Sortie (dB)",       -18.f, 6.f, 0.f, 1.f, 0.1f);
        return l;
    }
}

class RapStyleFx : public juce::AudioProcessor,
                   private APVTS::Listener,
                   private juce::AsyncUpdater
{
public:
    RapStyleFx()
        : AudioProcessor (BusesProperties()
                              .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                              .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          apvts (*this, nullptr, "STATE", makeLayout())
    {
        auto grab = [this] (const char* id) { return apvts.getRawParameterValue (id); };
        pStyle = grab ("style");       pPitch = grab ("pitch");       pReverb = grab ("reverb");
        pRevSize = grab ("reverbSize"); pDelay = grab ("delay");      pDelayFb = grab ("delayFb");
        pDelayDiv = grab ("delayDiv"); pDrive = grab ("drive");       pLofi = grab ("lofi");
        pLowpass = grab ("lowpass");   pHighpass = grab ("highpass"); pBass = grab ("bass");
        pAir = grab ("air");           pWidth = grab ("width");       pPump = grab ("pump");
        pChorus = grab ("chorus");     pMix = grab ("mix");           pOutput = grab ("output");

        apvts.addParameterListener ("style", this);
    }

    ~RapStyleFx() override
    {
        apvts.removeParameterListener ("style", this);
        cancelPendingUpdate();
    }

    // ---------------------------------------------------------------- Préréglages
    void parameterChanged (const juce::String&, float) override
    {
        if (loadingState.load()) return;
        triggerAsyncUpdate();
    }

    void handleAsyncUpdate() override
    {
        const int s = juce::jlimit (0, kNumStyles - 1, (int) pStyle->load());
        if (s == lastStyle) return;
        lastStyle = s;

        const auto& f = kStyles[s].fx;
        setParam (apvts, "pitch", f.pitch);          setParam (apvts, "reverb", f.reverb);
        setParam (apvts, "reverbSize", f.reverbSize); setParam (apvts, "delay", f.delay);
        setParam (apvts, "delayFb", f.delayFb);      setParam (apvts, "delayDiv", (float) f.delayDiv);
        setParam (apvts, "drive", f.drive);          setParam (apvts, "lofi", f.lofi);
        setParam (apvts, "lowpass", f.lowpass);      setParam (apvts, "highpass", f.highpass);
        setParam (apvts, "bass", f.bass);            setParam (apvts, "air", f.air);
        setParam (apvts, "width", f.width);          setParam (apvts, "pump", f.pump);
        setParam (apvts, "chorus", f.chorus);        setParam (apvts, "mix", f.mix);
        setParam (apvts, "output", f.output);
    }

    // ---------------------------------------------------------------- Audio
    void prepareToPlay (double sampleRate, int samplesPerBlock) override
    {
        sr = sampleRate;
        const juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) juce::jmax (1, samplesPerBlock), 2 };

        for (auto& p : pitchShifter) p.prepare (sampleRate);

        hp.prepare (spec);  hp.setType (juce::dsp::StateVariableTPTFilterType::highpass);
        lp.prepare (spec);  lp.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        hp.setResonance (0.707f);
        lp.setResonance (0.707f);

        lastBass = lastAir = 1000.f;  // force le calcul des coefficients
        for (auto& f : lowShelf)  f.reset();
        for (auto& f : highShelf) f.reset();

        chorus.prepare (spec);
        chorus.setRate (0.8f);
        chorus.setDepth (0.35f);
        chorus.setCentreDelay (7.0f);
        chorus.setFeedback (0.0f);
        chorus.setMix (0.0f);

        limiter.prepare (spec);
        limiter.setThreshold (-1.0f);
        limiter.setRelease (60.0f);

        reverb.setSampleRate (sampleRate);
        reverb.reset();

        delaySize = (int) (sampleRate * 3.0) + 8;
        delayL.assign ((size_t) delaySize, 0.f);
        delayR.assign ((size_t) delaySize, 0.f);
        delayW = 0;
        fbLpL = fbLpR = 0.f;

        delayTime.reset (sampleRate, 0.15);
        delayTime.setCurrentAndTargetValue ((float) (0.5 * sampleRate * 0.5));
        mixSmooth.reset (sampleRate, 0.03);
        mixSmooth.setCurrentAndTargetValue (pMix->load());
        outSmooth.reset (sampleRate, 0.03);
        outSmooth.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));

        dry.setSize (2, juce::jmax (1, samplesPerBlock));
        rev.setSize (2, juce::jmax (1, samplesPerBlock));
        crushHeld[0] = crushHeld[1] = 0.f;
        crushCount[0] = crushCount[1] = 0.f;
        internalPpq = 0.0;
    }

    void releaseResources() override {}

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override
    {
        return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
            && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
    }

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        juce::ScopedNoDenormals noDenormals;

        const int n = buffer.getNumSamples();
        if (buffer.getNumChannels() < 2 || n <= 0) return;

        if (n > dry.getNumSamples())
        {
            dry.setSize (2, n, false, false, true);
            rev.setSize (2, n, false, false, true);
        }

        // ------------------------------------------------ tempo / position
        double bpm = 120.0;
        double ppq = internalPpq;
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
            {
                if (auto b = pos->getBpm()) bpm = juce::jmax (30.0, *b);
                if (pos->getIsPlaying())
                    if (auto p = pos->getPpqPosition()) { ppq = *p; }
            }
        internalPpq += (double) n * bpm / 60.0 / sr;

        // ------------------------------------------------ paramètres
        const float pitchSt = pPitch->load();
        const float reverbA = pReverb->load();
        const float revSize = pRevSize->load();
        const float delayA  = pDelay->load();
        const float delayFb = pDelayFb->load();
        const int   divIdx  = juce::jlimit (0, 4, (int) pDelayDiv->load());
        const float drive   = pDrive->load();
        const float lofi    = pLofi->load();
        const float lpHz    = pLowpass->load();
        const float hpHz    = pHighpass->load();
        const float bassDb  = pBass->load();
        const float airDb   = pAir->load();
        const float width   = pWidth->load();
        const float pump    = pPump->load();
        const float chorusA = pChorus->load();

        mixSmooth.setTargetValue (pMix->load());
        outSmooth.setTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));
        delayTime.setTargetValue (juce::jlimit (64.0f, (float) (delaySize - 4),
                                                (float) (kDelayBeats[divIdx] * 60.0 / bpm * sr)));

        const bool doPitch = std::abs (pitchSt) > 0.01f;
        const float ratio  = std::pow (2.0f, pitchSt / 12.0f);
        const bool doHp    = hpHz > 22.f;
        const bool doLp    = lpHz < 19500.f;
        const bool doLofi  = lofi > 0.01f;
        const float hold   = 1.0f + lofi * lofi * 24.0f;
        const float levels = std::pow (2.0f, 15.0f - lofi * 8.0f);
        const bool doDrive = drive > 0.01f;
        const float dGain  = 1.0f + drive * 14.0f;
        const float dComp  = 1.1f / std::sqrt (dGain);

        hp.setCutoffFrequency (hpHz);
        lp.setCutoffFrequency (lpHz);

        if (bassDb != lastBass)
        {
            lastBass = bassDb;
            auto c = juce::dsp::IIR::Coefficients<float>::makeLowShelf (sr, 100.0f, 0.707f, juce::Decibels::decibelsToGain (bassDb));
            for (auto& f : lowShelf) f.coefficients = c;
        }
        if (airDb != lastAir)
        {
            lastAir = airDb;
            auto c = juce::dsp::IIR::Coefficients<float>::makeHighShelf (sr, 8000.0f, 0.707f, juce::Decibels::decibelsToGain (airDb));
            for (auto& f : highShelf) f.coefficients = c;
        }
        const bool doBass = std::abs (bassDb) > 0.05f;
        const bool doAir  = std::abs (airDb)  > 0.05f;

        float* io[2]  = { buffer.getWritePointer (0), buffer.getWritePointer (1) };
        float* dr[2]  = { dry.getWritePointer (0),    dry.getWritePointer (1) };

        // ------------------------------------------------ étape A : pitch, filtres, saturation
        for (int i = 0; i < n; ++i)
        {
            for (int ch = 0; ch < 2; ++ch)
            {
                float x = io[ch][i];

                if (doPitch) x = pitchShifter[ch].process (x, ratio);
                dr[ch][i] = x;

                if (doHp) x = hp.processSample (ch, x);

                if (doLofi)
                {
                    crushCount[ch] -= 1.0f;
                    if (crushCount[ch] <= 0.0f)
                    {
                        crushHeld[ch] = std::round (x * levels) / levels;
                        crushCount[ch] += hold;
                    }
                    x = crushHeld[ch];
                }

                if (doDrive) x = std::tanh (dGain * x) * dComp;
                if (doBass)  x = lowShelf[ch].processSample (x);
                if (doAir)   x = highShelf[ch].processSample (x);
                if (doLp)    x = lp.processSample (ch, x);

                io[ch][i] = x;
            }
        }

        // ------------------------------------------------ chorus
        if (chorusA > 0.01f)
        {
            chorus.setMix (chorusA * 0.5f);
            juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(), (size_t) 2, (size_t) n);
            chorus.process (juce::dsp::ProcessContextReplacing<float> (block));
        }

        // ------------------------------------------------ étape B : largeur + delay ping-pong
        const float delayGain = delayA * 0.9f;
        for (int i = 0; i < n; ++i)
        {
            float l = io[0][i];
            float r = io[1][i];

            if (width != 1.0f)
            {
                const float m = 0.5f * (l + r);
                const float s = 0.5f * (l - r) * width;
                l = m + s;
                r = m - s;
            }

            const float dt = delayTime.getNextValue();
            float pos = (float) delayW - dt;
            while (pos < 0.f) pos += (float) delaySize;
            const int   i0 = (int) pos;
            const float fr = pos - (float) i0;
            const int   a  = i0 % delaySize;
            const int   b  = (i0 + 1) % delaySize;
            const float yl = delayL[(size_t) a] * (1.f - fr) + delayL[(size_t) b] * fr;
            const float yr = delayR[(size_t) a] * (1.f - fr) + delayR[(size_t) b] * fr;

            fbLpL += 0.45f * (yl - fbLpL);
            fbLpR += 0.45f * (yr - fbLpR);

            delayL[(size_t) delayW] = l + fbLpR * delayFb;
            delayR[(size_t) delayW] = r + fbLpL * delayFb;
            if (++delayW >= delaySize) delayW = 0;

            io[0][i] = l + yl * delayGain;
            io[1][i] = r + yr * delayGain;
        }

        // ------------------------------------------------ reverb
        if (reverbA > 0.005f)
        {
            float* rv[2] = { rev.getWritePointer (0), rev.getWritePointer (1) };
            std::memcpy (rv[0], io[0], sizeof (float) * (size_t) n);
            std::memcpy (rv[1], io[1], sizeof (float) * (size_t) n);

            juce::Reverb::Parameters rp;
            rp.roomSize   = 0.3f + 0.7f * revSize;
            rp.damping    = 0.45f;
            rp.wetLevel   = 0.33f;
            rp.dryLevel   = 0.0f;
            rp.width      = 1.0f;
            rp.freezeMode = 0.0f;
            reverb.setParameters (rp);
            reverb.processStereo (rv[0], rv[1], n);

            const float rg = reverbA * 1.2f;
            for (int i = 0; i < n; ++i)
            {
                io[0][i] += rv[0][i] * rg;
                io[1][i] += rv[1][i] * rg;
            }
        }

        // ------------------------------------------------ pompage + mix + sortie
        float phase = (float) (ppq - std::floor (ppq));
        const float phaseInc = (float) (bpm / 60.0 / sr);
        for (int i = 0; i < n; ++i)
        {
            float g = 1.0f;
            if (pump > 0.005f)
            {
                const float p = 1.0f - phase;
                const float p2 = p * p;
                g = 1.0f - pump * p2 * p2;
            }
            phase += phaseInc;
            if (phase >= 1.0f) phase -= 1.0f;

            const float mixS = mixSmooth.getNextValue();
            const float outG = outSmooth.getNextValue();
            for (int ch = 0; ch < 2; ++ch)
                io[ch][i] = (dr[ch][i] * (1.0f - mixS) + io[ch][i] * mixS) * g * outG;
        }

        // ------------------------------------------------ limiteur de sécurité
        juce::dsp::AudioBlock<float> outBlock (buffer.getArrayOfWritePointers(), (size_t) 2, (size_t) n);
        limiter.process (juce::dsp::ProcessContextReplacing<float> (outBlock));
    }

    // ---------------------------------------------------------------- Divers
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "RapStyle FX"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& dest) override
    {
        if (auto xml = apvts.copyState().createXml())
            copyXmlToBinary (*xml, dest);
    }

    void setStateInformation (const void* data, int size) override
    {
        if (auto xml = getXmlFromBinary (data, size))
            if (xml->hasTagName (apvts.state.getType()))
            {
                loadingState = true;
                apvts.replaceState (juce::ValueTree::fromXml (*xml));
                lastStyle = juce::jlimit (0, kNumStyles - 1, (int) pStyle->load());
                loadingState = false;
            }
    }

    APVTS apvts;

private:
    std::atomic<float> *pStyle, *pPitch, *pReverb, *pRevSize, *pDelay, *pDelayFb, *pDelayDiv, *pDrive, *pLofi,
                       *pLowpass, *pHighpass, *pBass, *pAir, *pWidth, *pPump, *pChorus, *pMix, *pOutput;

    std::atomic<bool> loadingState { false };
    int lastStyle = 0;

    double sr = 44100.0;
    double internalPpq = 0.0;

    PitchShifter pitchShifter[2];
    juce::dsp::StateVariableTPTFilter<float> hp, lp;
    juce::dsp::IIR::Filter<float> lowShelf[2], highShelf[2];
    float lastBass = 1000.f, lastAir = 1000.f;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::Limiter<float> limiter;
    juce::Reverb reverb;

    std::vector<float> delayL, delayR;
    int delaySize = 1, delayW = 0;
    float fbLpL = 0.f, fbLpR = 0.f;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> delayTime, mixSmooth, outSmooth;

    float crushHeld[2] = { 0.f, 0.f }, crushCount[2] = { 0.f, 0.f };

    juce::AudioBuffer<float> dry, rev;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RapStyleFx)
};

// ====================================================================== Éditeur
class RapStyleFxEditor : public juce::AudioProcessorEditor
{
public:
    explicit RapStyleFxEditor (RapStyleFx& p) : juce::AudioProcessorEditor (&p)
    {
        applyLook (look);
        setLookAndFeel (&look);

        title.setText ("RapStyle FX", juce::dontSendNotification);
        title.setFont (juce::Font (juce::FontOptions (24.0f, juce::Font::bold)));
        title.setColour (juce::Label::textColourId, Palette::accent());
        addAndMakeVisible (title);

        styleLabel.setText (U ("Style / artiste"), juce::dontSendNotification);
        styleLabel.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (styleLabel);

        styleBox.addItemList (styleNames(), 1);
        addAndMakeVisible (styleBox);
        styleAtt = std::make_unique<APVTS::ComboBoxAttachment> (p.apvts, "style", styleBox);

        divCombo = std::make_unique<Combo> (p.apvts, "delayDiv", U ("Division du delay"));
        addAndMakeVisible (*divCombo);

        const std::pair<const char*, const char*> list[] =
        {
            { "pitch", "Pitch" },       { "drive", "Saturation" },  { "lofi", "Lo-fi" },
            { "highpass", "Passe-haut" }, { "lowpass", "Passe-bas" }, { "bass", "Graves" },
            { "air", "Air" },           { "chorus", "Chorus" },     { "width", "Largeur" },
            { "delay", "Delay" },       { "delayFb", "Feedback" },  { "reverb", "Reverb" },
            { "reverbSize", "Taille reverb" }, { "pump", "Pompage" }, { "mix", "Mix" }, { "output", "Sortie" }
        };
        for (auto& e : list)
        {
            knobs.push_back (std::make_unique<Knob> (p.apvts, e.first, U (e.second)));
            addAndMakeVisible (*knobs.back());
        }

        setSize (860, 380);
    }

    ~RapStyleFxEditor() override { setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override { paintBackground (g, getLocalBounds()); }

    void resized() override
    {
        auto r = getLocalBounds().reduced (16);
        auto top = r.removeFromTop (56);
        title.setBounds (top.removeFromLeft (220));
        divCombo->setBounds (top.removeFromRight (170));
        top.removeFromRight (16);
        styleLabel.setBounds (top.removeFromTop (18));
        styleBox.setBounds (top.removeFromTop (28));

        r.removeFromTop (10);
        const int cols = 8, rows = 2;
        const int cw = r.getWidth() / cols, ch = r.getHeight() / rows;
        for (size_t i = 0; i < knobs.size(); ++i)
            knobs[i]->setBounds (r.getX() + (int) (i % cols) * cw, r.getY() + (int) (i / cols) * ch, cw, ch);
    }

private:
    juce::LookAndFeel_V4 look;
    juce::Label title, styleLabel;
    juce::ComboBox styleBox;
    std::unique_ptr<APVTS::ComboBoxAttachment> styleAtt;
    std::unique_ptr<Combo> divCombo;
    std::vector<std::unique_ptr<Knob>> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RapStyleFxEditor)
};

juce::AudioProcessorEditor* RapStyleFx::createEditor() { return new RapStyleFxEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RapStyleFx(); }
