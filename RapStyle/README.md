# RapStyle – 2 plugins VST3 pour FL Studio (Windows)

Ce projet contient **deux plugins** :

| Plugin | Type dans FL Studio | À quoi il sert |
|---|---|---|
| **RapStyle FX** | Effet (slot du mixer) | Tu passes ta loop **audio** (créée dans FL ou importée) dedans. Il applique une chaîne d'effets réglée selon le style choisi : pitch, saturation, lo-fi, filtres, graves/aigus, chorus, largeur stéréo, delay ping-pong synchro tempo, reverb, pompage sidechain, limiteur. |
| **RapStyle MIDI** | Instrument (Channel Rack) | Tu joues / dessines ta **mélodie MIDI** dedans. Il la remet dans la gamme du style, ajoute une basse 808, des harmonies, des roulements, change l'octave, humanise, puis la joue avec un synthé interne (5 sons). Il renvoie aussi le MIDI transformé en sortie. |

**28 styles** : neutre, PNL, Travis Scott (2014 / Astroworld / Utopia), EsDeeKid, Playboi Carti, Future, Metro Boomin, Drake/OVO, Juice WRLD, Lil Uzi Vert, Kanye West (chipmunk soul), Freeze Corleone, Ninho, Booba, SCH, Damso, Jul, Gazo (drill FR), Central Cee (UK drill), Lil Baby/Gunna, A$AP Rocky (cloud / chopped & screwed), Lil Peep, Laylow, boom bap, phonk, plugg.

> Important : ce sont des **réglages inspirés** de l'ambiance de chaque artiste (effets, gammes, rythmique), pas une IA qui clone un son. Choisis un style, puis ajuste les boutons à ton goût.

## 1. Compiler (Windows)

### Option A – sur ton PC
1. Installe **Visual Studio 2022 Community** (gratuit) en cochant « Développement Desktop en C++ » (CMake et Git sont inclus), ou installe CMake + Git à part.
2. Ouvre « Developer PowerShell for VS 2022 » dans ce dossier, puis :
   ```
   cmake -B build -G "Visual Studio 17 2022" -A x64
   cmake --build build --config Release --parallel
   ```
   (la première fois, JUCE est téléchargé automatiquement, compte quelques minutes)
3. Tu obtiens deux dossiers :
   - `build\RapStyleFX_artefacts\Release\VST3\RapStyle FX.vst3`
   - `build\RapStyleMIDI_artefacts\Release\VST3\RapStyle MIDI.vst3`

### Option B – sans rien installer (GitHub)
1. Crée un dépôt GitHub (gratuit) et envoie-y ce dossier.
2. Onglet **Actions** → « Build Windows VST3 » → **Run workflow**.
3. Quand c'est fini, télécharge l'artefact **RapStyle-VST3-Windows** (zip avec les deux plugins).

## 2. Installer dans FL Studio
1. Copie les deux dossiers `.vst3` dans `C:\Program Files\Common Files\VST3\`.
2. FL Studio : **Options → Manage plugins → Find installed plugins** (scan).
3. Utilisation :
   - **Effet** : clique sur un slot d'effet du mixer → *RapStyle FX*.
   - **MIDI** : Channel Rack → **+** → *RapStyle MIDI*, puis dessine ta mélodie dans le piano roll de ce canal.
4. FL Studio 21 ou plus récent est conseillé (support VST3 complet).

## 3. Mode d'emploi rapide
- **RapStyle FX** : choisis le style → tous les boutons se règlent seuls. Ajuste ensuite *Mix* (dosage de l'effet), *Pitch*, *Reverb*, etc. Le pitch est toujours appliqué (même si Mix est à 0).
- **RapStyle MIDI** : choisis le style, puis règle la **Tonalité** (la note de base de ton morceau, ex. La si ta mélodie est en La mineur). Le plugin recale chaque note dans la gamme du style. Active/désactive *Transformation* pour comparer avant/après.
- Les deux plugins peuvent se chaîner : *RapStyle MIDI* (son) → *RapStyle FX* sur la même piste.

## 4. Limites (à connaître)
- Un loop **audio** ne peut pas être « réécrit » en notes : le plugin FX change surtout le **son** (effets), pas les notes. Pour changer les notes, il faut la version MIDI.
- Le pitch shifter est volontairement simple (temps réel, léger artefacts sur les gros décalages).
- La sortie MIDI vers un autre instrument dépend de la façon dont FL Studio route les VST3 (utilise Patcher si besoin) : le synthé interne fonctionne dans tous les cas.
- Plugin non testé dans FL Studio lui-même au moment de la livraison : il compile, mais dis-moi tout bug rencontré et je le corrige.

## 5. Ajouter ou modifier un style
Ouvre `Source/Styles.h`, tableau `kStyles` : chaque ligne = un style (partie effets + partie MIDI). Copie une ligne, change le nom et les valeurs, recompile.

## Structure
```
CMakeLists.txt            projet JUCE (télécharge JUCE tout seul)
Source/Styles.h           les 28 styles + gammes
Source/Common.h           paramètres + composants d'interface
Source/FxPlugin.cpp       plugin effet audio
Source/MidiPlugin.cpp     plugin MIDI + synthé interne
.github/workflows/        compilation Windows automatique
```
