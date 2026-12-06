// RapStyle MIDI : instrument + transformateur de mélodies MIDI.
// Il reçoit les notes de ta mélodie (piano roll de FL Studio), les remet dans la gamme du style,
// ajoute basse 808 / harmonies / roulements, change l'octave, humanise, puis joue le résultat
// avec un petit synthé interne (et renvoie aussi le MIDI transformé en sortie).

#include "Common.h"

using namespace RapStyle;

namespace
{
    APVTS::ParameterLayout makeLayout()
    {
        APVTS::ParameterLayout l;
        addChoice (l, "style",        "Style", styleNames(), 0);
        addBool   (l, "active",       "Transformation active", true);
        addChoice (l, "key",          "Tonalité",            keyNames(), 0);
        addChoice (l, "scale",        "Gamme",               scaleNames(), 0);
        addInt    (l, "octave",       "Octave",              -3, 3, 0);
        addFloat  (l, "sub",          "Basse 808",           0.f, 1.f, 0.f);
        addChoice (l, "harmony",      "Harmonie",            harmonyNames(), 0);
        addFloat  (l, "ratchet",      "Roulements",          0.f, 1.f, 0.f);
        addInt    (l, "ratchetCount", "Répétitions",         1, 4, 2);
        addChoice (l, "ratchetRate",  "Vitesse roulements",  ratchetRateNames(), 0);
        addChoice (l, "maxLen",       "Longueur max notes",  maxLenNames(), 0);
        addFloat  (l, "human",        "Humanisation",        0.f, 1.f, 0.f);
        addChoice (l, "sound",        "Son interne",         soundNames(), 2);
        addBool   (l, "synthOn",      "Synthé interne actif", true);
        addFloat  (l, "level",        "Volume (dB)",         -24.f, 6.f, -6.f, 1.f, 0.1f);
        return l;
    }

    // ------------------------------------------------------------------ Réglages lus à chaque bloc
    struct Settings
    {
        bool  active = true;
        int   root = 0, scale = 0, octave = 0, harmony = 0;
        int   ratchetCount = 1, ratchetRate = 0, maxLen = 0;
        float sub = 0.f, ratchet = 0.f, human = 0.f;
    };

    // ------------------------------------------------------------------ Transformateur MIDI
    class MidiTransformer
    {
    public:
        void prepare (double sampleRate)
        {
            sr = sampleRate;
            pending.clear();
            pending.reserve (512);
            reset();
        }

        void reset()
        {
            pending.clear();
            for (auto& a : active) a.count = 0;
            clock = 0;
        }

        void process (const juce::MidiBuffer& in, juce::MidiBuffer& out, int numSamples, double bpm, const Settings& s)
        {
            const double spb = sr * 60.0 / juce::jmax (30.0, bpm);   // échantillons par temps
            const juce::int64 blockStart = clock;
            const juce::int64 blockEnd   = clock + numSamples;

            for (const auto meta : in)
            {
                const auto msg = meta.getMessage();
                const int  pos = juce::jlimit (0, numSamples - 1, meta.samplePosition);
                const juce::int64 now = blockStart + pos;

                flush (out, blockStart, numSamples, now);

                if (msg.isNoteOn())
                {
                    if (s.active) noteOn (msg, pos, out, now, spb, s);
                    else          out.addEvent (msg, pos);
                }
                else if (msg.isNoteOff())
                {
                    noteOff (msg, pos, out);
                }
                else
                {
                    out.addEvent (msg, pos);
                }
            }

            flush (out, blockStart, numSamples, blockEnd - 1);
            clock = blockEnd;
        }

    private:
        struct Active  { int count = 0; int channel = 1; int notes[8] = {}; };
        struct Pending { juce::int64 time; bool on; int inputNote; int channel; int note; int vel; };

        double sr = 44100.0;
        juce::int64 clock = 0;
        Active active[128];
        std::vector<Pending> pending;
        juce::Random rng;

        static bool contains (const int* arr, int count, int v)
        {
            for (int i = 0; i < count; ++i) if (arr[i] == v) return true;
            return false;
        }

        int snap (int note, const Settings& s) const
        {
            if (s.scale <= 0 || s.scale >= 9) return note;

            const int rel  = ((note - s.root) % 12 + 12) % 12;
            const int base = note - rel;
            int best = kScaleIv[s.scale][0];
            int bestDist = 99;
            for (int k = 0; k < kScaleLen[s.scale]; ++k)
            {
                const int d = std::abs (kScaleIv[s.scale][k] - rel);
                if (d < bestDist) { bestDist = d; best = kScaleIv[s.scale][k]; }
            }
            if (12 - rel < bestDist) best = 12;
            return juce::jlimit (0, 127, base + best);
        }

        void flush (juce::MidiBuffer& out, juce::int64 blockStart, int numSamples, juce::int64 upTo)
        {
            for (size_t i = 0; i < pending.size();)
            {
                const auto e = pending[i];
                if (e.time <= upTo)
                {
                    const int pos = (int) juce::jlimit<juce::int64> (0, numSamples - 1, e.time - blockStart);
                    if (e.on) out.addEvent (juce::MidiMessage::noteOn (e.channel, e.note, (juce::uint8) e.vel), pos);
                    else      out.addEvent (juce::MidiMessage::noteOff (e.channel, e.note), pos);
                    pending.erase (pending.begin() + (std::ptrdiff_t) i);
                }
                else
                {
                    ++i;
                }
            }
        }

        void erasePending (int inputNote)
        {
            for (size_t i = 0; i < pending.size();)
            {
                if (pending[i].inputNote == inputNote) pending.erase (pending.begin() + (std::ptrdiff_t) i);
                else ++i;
            }
        }

        void releaseActive (int n, juce::MidiBuffer& out, int pos)
        {
            auto& a = active[n];
            for (int i = 0; i < a.count; ++i)
                out.addEvent (juce::MidiMessage::noteOff (a.channel, a.notes[i]), pos);
            a.count = 0;
            erasePending (n);
        }

        void noteOff (const juce::MidiMessage& m, int pos, juce::MidiBuffer& out)
        {
            const int n = m.getNoteNumber();
            if (active[n].count == 0) { out.addEvent (m, pos); return; }
            releaseActive (n, out, pos);
        }

        void noteOn (const juce::MidiMessage& m, int pos, juce::MidiBuffer& out,
                     juce::int64 now, double spb, const Settings& s)
        {
            const int n  = m.getNoteNumber();
            const int ch = m.getChannel();
            releaseActive (n, out, pos);

            const bool bassIn = n < 48;   // les notes graves ne sont pas déplacées d'octave ni doublées

            int vel = m.getVelocity();
            if (s.human > 0.001f)
                vel = juce::jlimit (1, 127, vel + (int) ((rng.nextFloat() * 2.f - 1.f) * s.human * 20.f));

            int notes[8] = {};
            int vels[8]  = {};
            int cnt = 0;

            int base = snap (n, s);
            if (! bassIn) base = juce::jlimit (0, 127, base + 12 * s.octave);
            notes[cnt] = base; vels[cnt] = vel; ++cnt;

            if (! bassIn)
            {
                const int h = juce::jlimit (0, 5, s.harmony);
                for (int k = 0; k < kHarmonyLen[h] && cnt < 6; ++k)
                {
                    const int hn = snap (base + kHarmonyIv[h][k], s);
                    if (hn <= 127 && ! contains (notes, cnt, hn))
                    {
                        notes[cnt] = hn;
                        vels[cnt]  = juce::jmax (1, (int) (vel * 0.6f));
                        ++cnt;
                    }
                }
            }
            const int melodic = cnt;

            if (! bassIn && s.sub > 0.02f)
            {
                int b = base;
                while (b > 40) b -= 12;
                while (b < 28) b += 12;
                if (! contains (notes, cnt, b))
                {
                    notes[cnt] = b;
                    vels[cnt]  = juce::jlimit (1, 127, (int) (vel * (0.5f + 0.5f * s.sub)));
                    ++cnt;
                }
            }

            auto& a = active[n];
            a.channel = ch;
            a.count = cnt;
            for (int i = 0; i < cnt; ++i)
            {
                a.notes[i] = notes[i];
                out.addEvent (juce::MidiMessage::noteOn (ch, notes[i], (juce::uint8) vels[i]), pos);
            }

            // longueur maximale (staccato)
            juce::int64 autoOff = -1;
            if (s.maxLen > 0 && s.maxLen < 5)
            {
                autoOff = now + (juce::int64) (kMaxLenBeats[s.maxLen] * spb);
                for (int i = 0; i < cnt; ++i)
                    push ({ autoOff, false, n, ch, notes[i], 0 });
            }

            // roulements (retrigger)
            if (! bassIn && s.ratchet > 0.001f && rng.nextFloat() < s.ratchet)
            {
                const double step = kRatchetBeats[juce::jlimit (0, 2, s.ratchetRate)] * spb;
                for (int k = 1; k <= s.ratchetCount; ++k)
                {
                    const juce::int64 t = now + (juce::int64) (step * k);
                    if (autoOff >= 0 && t >= autoOff - 2) break;
                    const float decay = 1.0f - 0.12f * (float) k;
                    for (int i = 0; i < melodic; ++i)
                    {
                        push ({ t - 1, false, n, ch, notes[i], 0 });
                        push ({ t, true, n, ch, notes[i], juce::jmax (1, (int) (vels[i] * decay)) });
                    }
                }
            }
        }

        void push (const Pending& p)
        {
            if (pending.size() < 480) pending.push_back (p);
        }
    };

    // ------------------------------------------------------------------ Synthé interne
    struct SynthSettings
    {
        std::atomic<int>   sound { 2 };
        std::atomic<float> gain  { 0.5f };
    };

    class RapSound : public juce::SynthesiserSound
    {
    public:
        bool appliesToNote (int) override    { return true; }
        bool appliesToChannel (int) override { return true; }
    };

    class RapVoice : public juce::SynthesiserVoice
    {
    public:
        explicit RapVoice (SynthSettings& s) : cfg (s) {}

        bool canPlaySound (juce::SynthesiserSound* s) override { return dynamic_cast<RapSound*> (s) != nullptr; }

        void setCurrentPlaybackSampleRate (double newRate) override
        {
            juce::SynthesiserVoice::setCurrentPlaybackSampleRate (newRate);
            adsr.setSampleRate (newRate > 0.0 ? newRate : 44100.0);
        }

        void startNote (int midiNote, float velocity, juce::SynthesiserSound*, int) override
        {
            const double sr = getSampleRate() > 0.0 ? getSampleRate() : 44100.0;
            freq    = 440.0 * std::pow (2.0, (midiNote - 69) / 12.0);
            velGain = std::pow (juce::jlimit (0.f, 1.f, velocity), 1.3f) * 0.45f;
            ph1 = ph2 = ph3 = 0.f;
            age = 0.f;
            lp = 0.f;
            kind = midiNote < 48 ? 5 : juce::jlimit (0, 4, cfg.sound.load());

            juce::ADSR::Parameters ap { 0.002f, 0.5f, 0.75f, 0.45f };
            float cutoff = 0.f;   // 0 = pas de filtre
            switch (kind)
            {
                case 0: ap = { 0.002f, 0.8f, 0.12f, 0.7f };  break;                       // cloche
                case 1: ap = { 0.12f, 0.6f, 0.75f, 0.9f };  cutoff = 1100.f; break;       // pad sombre
                case 2: ap = { 0.003f, 0.7f, 0.2f, 0.35f }; cutoff = 5000.f; break;       // clavier
                case 3: ap = { 0.002f, 0.28f, 0.08f, 0.2f }; cutoff = 3200.f; break;      // pluck saw
                case 4: ap = { 0.04f, 0.2f, 0.85f, 0.45f }; cutoff = 6000.f; break;       // flûte
                default: break;                                                           // 808
            }
            lpCoef = cutoff > 0.f ? 1.0f - std::exp (-juce::MathConstants<float>::twoPi * cutoff / (float) sr) : 1.0f;

            adsr.setSampleRate (sr);
            adsr.setParameters (ap);
            adsr.noteOn();
        }

        void stopNote (float, bool allowTailOff) override
        {
            if (allowTailOff) adsr.noteOff();
            else { adsr.reset(); clearCurrentNote(); }
        }

        void pitchWheelMoved (int) override {}
        void controllerMoved (int, int) override {}

        void renderNextBlock (juce::AudioBuffer<float>& out, int startSample, int numSamples) override
        {
            const float dt = (float) (1.0 / (getSampleRate() > 0.0 ? getSampleRate() : 44100.0));
            const float twoPi = juce::MathConstants<float>::twoPi;
            const float level = cfg.gain.load();

            for (int i = 0; i < numSamples; ++i)
            {
                if (! adsr.isActive()) { clearCurrentNote(); break; }

                const float env = adsr.getNextSample();
                float f = (float) freq;
                float s = 0.f;

                switch (kind)
                {
                    case 5:   // 808 : sinus avec glissando de hauteur + saturation
                        f *= 1.0f + 1.6f * std::exp (-age * 30.0f);
                        ph1 += f * dt;  ph1 -= std::floor (ph1);
                        s = std::tanh (1.8f * std::sin (twoPi * ph1));
                        break;

                    case 0:   // cloche
                        ph1 += f * dt;  ph1 -= std::floor (ph1);
                        s = 0.6f * (std::sin (twoPi * ph1)
                                    + 0.5f * std::exp (-age * 5.0f) * std::sin (twoPi * 2.0f * ph1)
                                    + 0.3f * std::exp (-age * 9.0f) * std::sin (twoPi * 3.0f * ph1));
                        break;

                    case 1:   // pad sombre : deux scies désaccordées + sub
                        ph1 += f * 1.004f * dt;  ph1 -= std::floor (ph1);
                        ph2 += f * 0.996f * dt;  ph2 -= std::floor (ph2);
                        ph3 += f * 0.5f * dt;    ph3 -= std::floor (ph3);
                        s = 0.3f * ((2.f * ph1 - 1.f) + (2.f * ph2 - 1.f)) + 0.35f * std::sin (twoPi * ph3);
                        break;

                    case 2:   // clavier
                        ph1 += f * dt;  ph1 -= std::floor (ph1);
                        s = 0.7f * (std::sin (twoPi * ph1) + 0.3f * std::exp (-age * 3.0f) * std::sin (twoPi * 2.0f * ph1)
                                    + 0.12f * std::sin (twoPi * 3.0f * ph1));
                        break;

                    case 3:   // pluck saw
                        ph1 += f * dt;  ph1 -= std::floor (ph1);
                        s = 0.5f * (2.f * ph1 - 1.f);
                        break;

                    case 4:   // flûte / air avec vibrato léger
                        f *= 1.0f + 0.004f * std::sin (twoPi * 5.2f * age);
                        ph1 += f * dt;  ph1 -= std::floor (ph1);
                        s = 0.8f * std::sin (twoPi * ph1) + 0.15f * std::sin (twoPi * 3.0f * ph1);
                        break;

                    default: break;
                }
                age += dt;

                if (lpCoef < 1.0f && kind != 5) { lp += lpCoef * (s - lp); s = lp; }

                s *= env * velGain * level;
                for (int ch = 0; ch < out.getNumChannels(); ++ch)
                    out.addSample (ch, startSample + i, s);
            }
        }

    private:
        SynthSettings& cfg;
        juce::ADSR adsr;
        double freq = 440.0;
        float velGain = 0.f, age = 0.f, lp = 0.f, lpCoef = 1.f;
        float ph1 = 0.f, ph2 = 0.f, ph3 = 0.f;
        int kind = 2;
    };
}

class RapStyleMidi : public juce::AudioProcessor,
                     private APVTS::Listener,
                     private juce::AsyncUpdater
{
public:
    RapStyleMidi()
        : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          apvts (*this, nullptr, "STATE", makeLayout())
    {
        auto grab = [this] (const char* id) { return apvts.getRawParameterValue (id); };
        pStyle = grab ("style");   pActive = grab ("active");   pKey = grab ("key");       pScale = grab ("scale");
        pOctave = grab ("octave"); pSub = grab ("sub");         pHarmony = grab ("harmony");
        pRatchet = grab ("ratchet"); pRatchetCount = grab ("ratchetCount"); pRatchetRate = grab ("ratchetRate");
        pMaxLen = grab ("maxLen"); pHuman = grab ("human");     pSound = grab ("sound");
        pSynthOn = grab ("synthOn"); pLevel = grab ("level");

        for (int i = 0; i < 12; ++i) synth.addVoice (new RapVoice (synthCfg));
        synth.addSound (new RapSound());

        apvts.addParameterListener ("style", this);
    }

    ~RapStyleMidi() override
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

        const auto& m = kStyles[s].midi;
        setParam (apvts, "scale", (float) m.scale);            setParam (apvts, "octave", (float) m.octave);
        setParam (apvts, "sub", m.sub);                         setParam (apvts, "harmony", (float) m.harmony);
        setParam (apvts, "ratchet", m.ratchet);                 setParam (apvts, "ratchetCount", (float) m.ratchetCount);
        setParam (apvts, "ratchetRate", (float) m.ratchetRate); setParam (apvts, "maxLen", (float) m.maxLen);
        setParam (apvts, "human", m.human);                     setParam (apvts, "sound", (float) m.sound);
    }

    // ---------------------------------------------------------------- Audio / MIDI
    void prepareToPlay (double sampleRate, int) override
    {
        transformer.prepare (sampleRate);
        synth.setCurrentPlaybackSampleRate (sampleRate);
        sr = sampleRate;
        synthWasOn = true;
    }

    void releaseResources() override {}

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override
    {
        return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
    }

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override
    {
        juce::ScopedNoDenormals noDenormals;
        const int n = buffer.getNumSamples();

        double bpm = 120.0;
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
                if (auto b = pos->getBpm()) bpm = *b;

        Settings s;
        s.active       = pActive->load() > 0.5f;
        s.root         = juce::jlimit (0, 11, (int) pKey->load());
        s.scale        = (int) pScale->load();
        s.octave       = (int) pOctave->load();
        s.harmony      = (int) pHarmony->load();
        s.ratchetCount = (int) pRatchetCount->load();
        s.ratchetRate  = (int) pRatchetRate->load();
        s.maxLen       = (int) pMaxLen->load();
        s.sub          = pSub->load();
        s.ratchet      = pRatchet->load();
        s.human        = pHuman->load();

        juce::MidiBuffer incoming;
        incoming.swapWith (midi);
        midi.clear();
        transformer.process (incoming, midi, n, bpm, s);

        buffer.clear();

        const bool synthOn = pSynthOn->load() > 0.5f;
        if (synthOn)
        {
            synthCfg.sound.store ((int) pSound->load());
            synthCfg.gain.store (juce::Decibels::decibelsToGain (pLevel->load()));
            synth.renderNextBlock (buffer, midi, 0, n);
        }
        else if (synthWasOn)
        {
            synth.allNotesOff (0, false);
        }
        synthWasOn = synthOn;
    }

    // ---------------------------------------------------------------- Divers
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "RapStyle MIDI"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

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
    std::atomic<float> *pStyle, *pActive, *pKey, *pScale, *pOctave, *pSub, *pHarmony, *pRatchet, *pRatchetCount,
                       *pRatchetRate, *pMaxLen, *pHuman, *pSound, *pSynthOn, *pLevel;

    std::atomic<bool> loadingState { false };
    int lastStyle = 0;

    double sr = 44100.0;
    bool synthWasOn = true;
    MidiTransformer transformer;
    SynthSettings synthCfg;
    juce::Synthesiser synth;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RapStyleMidi)
};

// ====================================================================== Éditeur
class RapStyleMidiEditor : public juce::AudioProcessorEditor
{
public:
    explicit RapStyleMidiEditor (RapStyleMidi& p) : juce::AudioProcessorEditor (&p)
    {
        applyLook (look);
        setLookAndFeel (&look);

        title.setText ("RapStyle MIDI", juce::dontSendNotification);
        title.setFont (juce::Font (juce::FontOptions (24.0f, juce::Font::bold)));
        title.setColour (juce::Label::textColourId, Palette::accent());
        addAndMakeVisible (title);

        styleLabel.setText (U ("Style / artiste"), juce::dontSendNotification);
        styleLabel.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (styleLabel);

        styleBox.addItemList (styleNames(), 1);
        addAndMakeVisible (styleBox);
        styleAtt = std::make_unique<APVTS::ComboBoxAttachment> (p.apvts, "style", styleBox);

        activeToggle = std::make_unique<Toggle> (p.apvts, "active", U ("Transformation"));
        synthToggle  = std::make_unique<Toggle> (p.apvts, "synthOn", U ("Synthé interne"));
        addAndMakeVisible (*activeToggle);
        addAndMakeVisible (*synthToggle);

        const std::pair<const char*, const char*> combos[] =
        {
            { "key", "Tonalité" }, { "scale", "Gamme" }, { "harmony", "Harmonie" },
            { "ratchetRate", "Vitesse roulements" }, { "maxLen", "Longueur max" }, { "sound", "Son interne" }
        };
        for (auto& e : combos)
        {
            combosUi.push_back (std::make_unique<Combo> (p.apvts, e.first, U (e.second)));
            addAndMakeVisible (*combosUi.back());
        }

        const std::pair<const char*, const char*> knobList[] =
        {
            { "octave", "Octave" }, { "sub", "Basse 808" }, { "ratchet", "Roulements" },
            { "ratchetCount", "Répétitions" }, { "human", "Humanisation" }, { "level", "Volume" }
        };
        for (auto& e : knobList)
        {
            knobs.push_back (std::make_unique<Knob> (p.apvts, e.first, U (e.second)));
            addAndMakeVisible (*knobs.back());
        }

        setSize (860, 380);
    }

    ~RapStyleMidiEditor() override { setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override { paintBackground (g, getLocalBounds()); }

    void resized() override
    {
        auto r = getLocalBounds().reduced (16);
        auto top = r.removeFromTop (56);
        title.setBounds (top.removeFromLeft (220));
        synthToggle->setBounds (top.removeFromRight (150).withTrimmedTop (18));
        activeToggle->setBounds (top.removeFromRight (150).withTrimmedTop (18));
        top.removeFromRight (10);
        styleLabel.setBounds (top.removeFromTop (18));
        styleBox.setBounds (top.removeFromTop (28));

        r.removeFromTop (14);
        auto row1 = r.removeFromTop (60);
        const int cw1 = row1.getWidth() / (int) combosUi.size();
        for (size_t i = 0; i < combosUi.size(); ++i)
            combosUi[i]->setBounds (row1.getX() + (int) i * cw1 + 6, row1.getY(), cw1 - 12, row1.getHeight());

        r.removeFromTop (10);
        const int cw2 = r.getWidth() / (int) knobs.size();
        for (size_t i = 0; i < knobs.size(); ++i)
            knobs[i]->setBounds (r.getX() + (int) i * cw2, r.getY(), cw2, r.getHeight());
    }

private:
    juce::LookAndFeel_V4 look;
    juce::Label title, styleLabel;
    juce::ComboBox styleBox;
    std::unique_ptr<APVTS::ComboBoxAttachment> styleAtt;
    std::unique_ptr<Toggle> activeToggle, synthToggle;
    std::vector<std::unique_ptr<Combo>> combosUi;
    std::vector<std::unique_ptr<Knob>> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RapStyleMidiEditor)
};

juce::AudioProcessorEditor* RapStyleMidi::createEditor() { return new RapStyleMidiEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RapStyleMidi(); }
