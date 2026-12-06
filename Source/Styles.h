#pragma once
// Table des styles partagée par les deux plugins (RapStyle FX et RapStyle MIDI).
// Chaque style = un réglage "effets audio" + un réglage "transformation MIDI".
// Ce sont des approximations de l'ambiance de chaque artiste, pas des copies exactes.

#include <juce_core/juce_core.h>

namespace RapStyle
{
    inline juce::String U (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    // ---------------------------------------------------------------- Effets audio
    struct FxPreset
    {
        float pitch;       // demi-tons (-12..12)
        float reverb;      // 0..1
        float reverbSize;  // 0..1
        float delay;       // 0..1
        float delayFb;     // 0..0.9
        int   delayDiv;    // index dans kDelayDivNames
        float drive;       // 0..1
        float lofi;        // 0..1
        float lowpass;     // Hz
        float highpass;    // Hz
        float bass;        // dB
        float air;         // dB
        float width;       // 0..2
        float pump;        // 0..1
        float chorus;      // 0..1
        float mix;         // 0..1
        float output;      // dB
    };

    // ---------------------------------------------------------------- MIDI
    struct MidiPreset
    {
        int   scale;        // index dans kScaleNames
        int   octave;       // décalage d'octaves de la mélodie
        float sub;          // 0..1 : note de basse 808 ajoutée sous la mélodie
        int   harmony;      // index dans kHarmonyNames
        float ratchet;      // 0..1 : probabilité de roulement (retrigger)
        int   ratchetCount; // 1..4 : nombre de répétitions
        int   ratchetRate;  // index dans kRatchetRateNames
        int   maxLen;       // index dans kMaxLenNames (longueur max des notes)
        float human;        // 0..1 : humanisation des vélocités
        int   sound;        // index dans kSoundNames
    };

    struct Style
    {
        const char* name;
        FxPreset    fx;
        MidiPreset  midi;
    };

    // Ordre FxPreset  : pitch, reverb, size, delay, fb, div, drive, lofi, lowpass, highpass, bass, air, width, pump, chorus, mix, out
    // Ordre MidiPreset: scale, octave, sub, harmony, ratchet, count, rate, maxLen, human, sound
    inline const Style kStyles[] =
    {
        { "Original (neutre)",
          { 0, 0.00f, 0.50f, 0.00f, 0.30f, 1, 0.00f, 0.00f, 20000, 20, 0, 0, 1.0f, 0.00f, 0.00f, 1.00f, 0 },
          { 0, 0, 0.00f, 0, 0.00f, 1, 0, 0, 0.00f, 2 } },

        { "PNL - Deux frères / QLF",
          { 0, 0.55f, 0.85f, 0.35f, 0.45f, 2, 0.10f, 0.00f, 12000, 40, 2, 2, 1.4f, 0.15f, 0.35f, 0.55f, 0 },
          { 3, 0, 0.60f, 1, 0.00f, 1, 0, 0, 0.20f, 4 } },

        { "Travis Scott 2014 - Owl Pharaoh",
          { -2, 0.50f, 0.90f, 0.30f, 0.50f, 1, 0.35f, 0.15f, 6500, 30, 4, -3, 1.3f, 0.25f, 0.40f, 0.65f, -1 },
          { 1, -1, 0.90f, 2, 0.15f, 2, 0, 0, 0.25f, 1 } },

        { "Travis Scott - Astroworld",
          { 0, 0.40f, 0.80f, 0.30f, 0.40f, 1, 0.25f, 0.05f, 11000, 30, 4, 1, 1.5f, 0.30f, 0.25f, 0.70f, -1 },
          { 2, 0, 0.80f, 5, 0.25f, 2, 0, 3, 0.25f, 3 } },

        { "Travis Scott - Utopia",
          { -1, 0.60f, 0.95f, 0.35f, 0.50f, 2, 0.30f, 0.10f, 9000, 35, 3, 0, 1.5f, 0.20f, 0.30f, 0.70f, -1 },
          { 3, -1, 0.80f, 2, 0.20f, 2, 1, 0, 0.30f, 1 } },

        { "EsDeeKid - Rebel",
          { -1, 0.45f, 0.80f, 0.25f, 0.40f, 1, 0.50f, 0.30f, 7500, 35, 6, -4, 1.2f, 0.25f, 0.15f, 0.80f, -2 },
          { 1, 0, 1.00f, 1, 0.35f, 3, 0, 2, 0.30f, 0 } },

        { "Playboi Carti - Die Lit / rage",
          { 0, 0.25f, 0.50f, 0.15f, 0.30f, 3, 0.60f, 0.15f, 16000, 60, 5, 3, 1.2f, 0.40f, 0.10f, 0.85f, -3 },
          { 7, 1, 0.90f, 4, 0.40f, 3, 1, 1, 0.35f, 3 } },

        { "Future - Dirty Sprite / Honest",
          { -1, 0.45f, 0.80f, 0.20f, 0.35f, 2, 0.30f, 0.00f, 8000, 30, 5, -2, 1.2f, 0.20f, 0.10f, 0.70f, -1 },
          { 1, 0, 0.90f, 5, 0.10f, 2, 0, 0, 0.20f, 4 } },

        { "Metro Boomin - dark trap",
          { 0, 0.40f, 0.85f, 0.15f, 0.30f, 1, 0.30f, 0.05f, 9000, 30, 5, -1, 1.3f, 0.30f, 0.10f, 0.70f, -1 },
          { 2, 0, 0.90f, 2, 0.20f, 2, 0, 3, 0.20f, 1 } },

        { "Drake / OVO - ambiance 40",
          { 0, 0.50f, 0.80f, 0.30f, 0.35f, 2, 0.08f, 0.00f, 10000, 40, 2, 0, 1.4f, 0.10f, 0.30f, 0.60f, 0 },
          { 5, 0, 0.60f, 3, 0.00f, 1, 0, 0, 0.25f, 2 } },

        { "Juice WRLD - emo mélodique",
          { 0, 0.40f, 0.70f, 0.25f, 0.35f, 1, 0.10f, 0.00f, 14000, 40, 2, 2, 1.3f, 0.15f, 0.20f, 0.60f, 0 },
          { 1, 0, 0.50f, 2, 0.15f, 2, 1, 0, 0.30f, 2 } },

        { "Lil Uzi Vert - Eternal Atake",
          { 0, 0.30f, 0.60f, 0.25f, 0.40f, 3, 0.30f, 0.10f, 15000, 50, 4, 3, 1.4f, 0.35f, 0.20f, 0.75f, -2 },
          { 2, 1, 0.80f, 4, 0.30f, 3, 0, 2, 0.30f, 3 } },

        { "Kanye West - chipmunk soul",
          { 5, 0.15f, 0.40f, 0.00f, 0.20f, 1, 0.15f, 0.20f, 9000, 80, 1, -2, 1.0f, 0.00f, 0.10f, 1.00f, 0 },
          { 6, 1, 0.40f, 2, 0.00f, 1, 0, 0, 0.35f, 2 } },

        { "Freeze Corleone - drill sombre 667",
          { -2, 0.60f, 0.95f, 0.30f, 0.50f, 2, 0.25f, 0.10f, 7000, 35, 4, -4, 1.3f, 0.20f, 0.20f, 0.75f, -1 },
          { 4, -1, 0.90f, 1, 0.20f, 2, 2, 0, 0.20f, 1 } },

        { "Ninho - trap FR mélodique",
          { 0, 0.30f, 0.60f, 0.20f, 0.30f, 1, 0.20f, 0.00f, 13000, 40, 4, 1, 1.2f, 0.25f, 0.15f, 0.70f, -1 },
          { 1, 0, 0.80f, 2, 0.25f, 2, 0, 2, 0.25f, 2 } },

        { "Booba - Ultra / trône",
          { 0, 0.25f, 0.60f, 0.10f, 0.25f, 1, 0.35f, 0.00f, 11000, 40, 5, 0, 1.1f, 0.30f, 0.00f, 0.80f, -1 },
          { 2, 0, 0.90f, 1, 0.15f, 2, 0, 3, 0.20f, 0 } },

        { "SCH - JVLIVS cinématique",
          { -1, 0.50f, 0.90f, 0.20f, 0.30f, 2, 0.25f, 0.00f, 10000, 35, 4, 0, 1.4f, 0.20f, 0.20f, 0.70f, -1 },
          { 2, -1, 0.80f, 2, 0.10f, 2, 0, 0, 0.25f, 1 } },

        { "Damso - sombre et mélancolique",
          { -1, 0.45f, 0.85f, 0.30f, 0.45f, 2, 0.15f, 0.05f, 9000, 40, 3, -1, 1.3f, 0.10f, 0.25f, 0.65f, 0 },
          { 1, 0, 0.70f, 3, 0.00f, 1, 0, 0, 0.30f, 2 } },

        { "Jul - autotune marseillais",
          { 0, 0.30f, 0.60f, 0.25f, 0.35f, 1, 0.20f, 0.00f, 16000, 50, 3, 3, 1.3f, 0.30f, 0.30f, 0.70f, -1 },
          { 4, 1, 0.60f, 4, 0.30f, 2, 0, 2, 0.25f, 3 } },

        { "Gazo - drill FR",
          { -1, 0.30f, 0.70f, 0.15f, 0.30f, 1, 0.40f, 0.05f, 9500, 40, 6, -1, 1.1f, 0.20f, 0.05f, 0.80f, -2 },
          { 1, 0, 1.00f, 0, 0.30f, 3, 2, 1, 0.20f, 0 } },

        { "Central Cee - UK drill",
          { 0, 0.25f, 0.60f, 0.15f, 0.30f, 1, 0.30f, 0.00f, 12000, 40, 5, 1, 1.1f, 0.20f, 0.10f, 0.75f, -1 },
          { 1, 0, 1.00f, 0, 0.25f, 3, 2, 1, 0.20f, 2 } },

        { "Lil Baby / Gunna - trap mélodique",
          { 0, 0.30f, 0.65f, 0.20f, 0.35f, 2, 0.15f, 0.00f, 13000, 40, 3, 1, 1.2f, 0.20f, 0.15f, 0.65f, 0 },
          { 7, 0, 0.80f, 0, 0.20f, 2, 0, 0, 0.30f, 4 } },

        { "A$AP Rocky - cloud / chopped & screwed",
          { -4, 0.55f, 0.90f, 0.40f, 0.50f, 0, 0.15f, 0.15f, 6500, 40, 4, -3, 1.4f, 0.00f, 0.40f, 0.85f, 0 },
          { 1, -1, 0.70f, 2, 0.00f, 1, 0, 0, 0.30f, 1 } },

        { "Lil Peep - emo / guitare",
          { 0, 0.45f, 0.80f, 0.30f, 0.40f, 1, 0.30f, 0.20f, 12000, 60, 2, 0, 1.3f, 0.10f, 0.35f, 0.60f, 0 },
          { 1, 0, 0.50f, 2, 0.10f, 2, 0, 0, 0.35f, 3 } },

        { "Laylow - cyber futuriste",
          { 0, 0.40f, 0.80f, 0.30f, 0.45f, 3, 0.30f, 0.15f, 14000, 40, 3, 2, 1.5f, 0.30f, 0.40f, 0.75f, -1 },
          { 5, 1, 0.70f, 5, 0.30f, 3, 0, 2, 0.25f, 3 } },

        { "Boom bap - Mobb Deep / Pete Rock",
          { 0, 0.15f, 0.40f, 0.00f, 0.20f, 1, 0.25f, 0.35f, 6000, 90, 2, -5, 0.8f, 0.00f, 0.00f, 1.00f, 0 },
          { 1, 0, 0.50f, 3, 0.00f, 1, 0, 0, 0.40f, 2 } },

        { "Phonk (Memphis)",
          { -1, 0.30f, 0.60f, 0.20f, 0.35f, 1, 0.70f, 0.25f, 8000, 50, 6, -2, 1.1f, 0.40f, 0.10f, 0.85f, -3 },
          { 3, 0, 1.00f, 1, 0.45f, 3, 1, 1, 0.30f, 0 } },

        { "Plugg / pluggnb scintillant",
          { 0, 0.45f, 0.75f, 0.30f, 0.40f, 1, 0.10f, 0.00f, 18000, 60, 2, 4, 1.6f, 0.20f, 0.30f, 0.65f, -1 },
          { 7, 1, 0.60f, 4, 0.20f, 2, 0, 2, 0.30f, 0 } },
    };

    inline constexpr int kNumStyles = (int) (sizeof (kStyles) / sizeof (kStyles[0]));

    // ---------------------------------------------------------------- Noms des listes
    inline juce::StringArray styleNames()
    {
        juce::StringArray a;
        for (auto& s : kStyles) a.add (U (s.name));
        return a;
    }

    inline juce::StringArray delayDivNames()  { return { "1/4", "1/8", "1/8 pointée", "1/16", "1/8 triolet" }; }

    inline juce::StringArray keyNames()       { return { "Do (C)", "Do# (C#)", "Ré (D)", "Ré# (D#)", "Mi (E)", "Fa (F)",
                                                         "Fa# (F#)", "Sol (G)", "Sol# (G#)", "La (A)", "La# (A#)", "Si (B)" }; }

    inline juce::StringArray scaleNames()     { return { "Libre (aucune)", "Mineur naturel", "Mineur harmonique", "Phrygien",
                                                         "Phrygien dominant", "Dorien", "Majeur", "Pentatonique mineure", "Blues" }; }

    inline juce::StringArray harmonyNames()   { return { "Aucune", "Quinte (power)", "Accord mineur", "Accord 7e",
                                                         "Octave au-dessus", "Suspendu (sus)" }; }

    inline juce::StringArray ratchetRateNames(){ return { "1/16", "1/32", "1/16 triolet" }; }

    inline juce::StringArray maxLenNames()    { return { "Libre", "1/16 (très court)", "1/8", "1/4", "1/2" }; }

    inline juce::StringArray soundNames()     { return { "Cloche", "Pad sombre", "Clavier", "Pluck saw", "Flûte / air" }; }

    // ---------------------------------------------------------------- Gammes (demi-tons depuis la tonique)
    inline constexpr int kScaleLen[9] = { 12, 7, 7, 7, 7, 7, 7, 5, 6 };
    inline constexpr int kScaleIv[9][12] =
    {
        { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 },
        { 0, 2, 3, 5, 7, 8, 10 },
        { 0, 2, 3, 5, 7, 8, 11 },
        { 0, 1, 3, 5, 7, 8, 10 },
        { 0, 1, 4, 5, 7, 8, 10 },
        { 0, 2, 3, 5, 7, 9, 10 },
        { 0, 2, 4, 5, 7, 9, 11 },
        { 0, 3, 5, 7, 10 },
        { 0, 3, 5, 6, 7, 10 },
    };

    // Harmonies (demi-tons ajoutés au-dessus de la note)
    inline constexpr int kHarmonyLen[6] = { 0, 1, 2, 3, 1, 2 };
    inline constexpr int kHarmonyIv[6][3] = { { 0, 0, 0 }, { 7, 0, 0 }, { 3, 7, 0 }, { 3, 7, 10 }, { 12, 0, 0 }, { 5, 7, 0 } };

    inline constexpr float kRatchetBeats[3] = { 0.25f, 0.125f, 1.0f / 6.0f };
    inline constexpr float kMaxLenBeats[5]  = { 0.0f, 0.25f, 0.5f, 1.0f, 2.0f };
    inline constexpr float kDelayBeats[5]   = { 1.0f, 0.5f, 0.75f, 0.25f, 1.0f / 3.0f };
}
