# TapeChord v3.0 — Studio Upgrade To-Do List

## 1. Motor de Armonie & Acorduri ("Zero Ugly Chords")
- [ ] Rescriere voicing engine in `Source/Theory/PatternGenerator.h` (Drop-2, Open Spread, Quartal, Rootless — zero ciocniri de 1 semiton / clustere cromatice).
- [ ] Clash guard automat pe fiecare acord generat.
- [ ] Progresii muzicale curate pe fiecare stil (Nujabes, J Dilla, Jobim, Robert Glasper — fara `7b9` agresive aruncate aleatoriu pe stiluri chill; folosim `9sus4`, `13`, `maj9`, `6/9`, `m9`, `m11` curat).
- [ ] `voiceLead()` pe inversiuni pre-validate + buton `R` cu substitute armonice compatibile.
- [ ] Voicing-uri dedicate pentru Chitara (pozitii reale de chitara).

## 2. Librarie de Sunete Pro (High-Res Multi-Sampled, pana la ~1 GB OK!)
- [ ] Arhitectura cu librarie externa (`~/Library/Application Support/Antigravity Audio/TapeChord/Library/`) + lazy loading pe preset (scanare instant in Ableton).
- [ ] Keys HD: multi-sampling dens (la 1-3 semitonuri) + velocity layers + key-off/felt noise (Rhodes MkI, Felt Piano, Wurli, Pads, Kalimba, Harp).
- [ ] Guitars HD: Chitara clasica Nylon reala (Bossa), Jazz Hollowbody cu amp/cab warm, Neo-Soul Strat, Warm Acoustic.
- [ ] Bass HD: Upright Bass real, Flatwound P-Bass, Warm Sub/Moog Bass (mono <120Hz).
- [ ] 5+ Kit-uri de tobe dedicate pe stil (Bossa Brushes/Rim, Dusty Dilla/Boom-Bap, Lo-Fi House 909/808, City Pop, Bedroom Foley) cu velocity layers & round-robin.

## 3. DSP & Efecte de Studio
- [ ] Inlocuire `juce::Reverb` cu Reverb Plate/Hall (Dattorro) cald si lush.
- [ ] Drum Bus Glue Compressor + transient punch.
- [ ] Guitar Amp/Cabinet EQ & Acoustic Body Resonance + Keys velocity filter & analog stereo width.
- [ ] Ambiante HD stereo lungi (30-60s seamless).

## 4. Workflow Ableton: Efecte 100% utile
- [ ] Native Drag & Drop AUDIO (`.wav` 24-bit la 48kHz / DAW sample rate) cu cele 10 Tape FX randate (Full Mix + stem-uri).
- [ ] Plugin separat Audio Effect `TapeChord FX` (VST3 + AU) cu rack-ul de 10 Tape FX (incl. Dattorro Reverb) + 2-Slot Real Ambience pentru orice track din Ableton / Studio One, instalat automat prin acelasi installer.

## 5. UI Curat & Installer Instant
- [ ] Scoatere badge "Real CC0 Samples" si etichete "(Real)" din dropdown-uri (pastram 2K crisp UI + Zoom 90%-150%).
- [ ] Scoatere `auval -a` din `INSTALL_PREBUILT_MAC.command` (instalare in 2 secunde + instalare automata librarie HD).
