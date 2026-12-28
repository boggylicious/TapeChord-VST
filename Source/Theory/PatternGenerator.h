#pragma once

#include "MusicData.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <random>
#include <string>
#include <vector>

namespace tapechord {

struct ChordBar {
    int rootPc = 0;
    std::string quality = "maj9";
    std::string label = "Fmaj9";
    std::vector<int> notes;
    int bassNote = 41;
    bool locked = false;
};

struct NoteEvent {
    int bar = 0;
    int step = 0;        // 0..15 (16th notes)
    int midi = 60;
    float velocity = 0.75f;
    float durSteps = 4.0f;
    float offsetMs = 0.0f;
};

struct PatternConfig {
    int bars = 8;        // 4, 8, or 16
    int key = 5;         // 0..11
    int scale = SCALE_BOSSA_MAJ;
    float spice = 72.0f;
    float strumMs = 20.0f;
    bool turnarounds = true;
    int keysRhythm = KRHY_BOSSA;
    int guitarMode = GMODE_BOSSA;
    int bassStyle = BSTYLE_BOSSA;
    int drumStyle = DSTYLE_BOSSA;
    float swing = 53.0f;
    float snareLateMs = 8.0f;
    float foleyDensity = 55.0f;
};

struct FullPattern {
    int bars = 8;
    std::vector<ChordBar> chords;
    std::vector<NoteEvent> keysEvents;
    std::vector<NoteEvent> guitarEvents;
    std::vector<NoteEvent> bassEvents;
    std::array<std::array<float, 16>, kNumDrumLanes> drumGrid{};
};

class PatternGenerator {
public:
    PatternGenerator() : rng_(std::random_device{}()) {}

    void seed(uint32_t s) { rng_.seed(s); }

    FullPattern generateAll(const PatternConfig& cfg, const FullPattern* existing = nullptr, bool respectLocks = false) {
        FullPattern pat;
        pat.bars = (cfg.bars == 4 || cfg.bars == 8 || cfg.bars == 16) ? cfg.bars : 8;
        pat.drumGrid = generateDrumGrid(cfg);
        pat.chords = generateChords(cfg, existing, respectLocks);
        pat.keysEvents = generateKeysEvents(cfg, pat.chords);
        pat.guitarEvents = generateGuitarEvents(cfg, pat.chords);
        pat.bassEvents = generateBassEvents(cfg, pat.chords, pat.drumGrid);
        return pat;
    }

    void regenerateChordsOnly(const PatternConfig& cfg, FullPattern& pat, bool respectLocks) {
        pat.bars = (cfg.bars == 4 || cfg.bars == 8 || cfg.bars == 16) ? cfg.bars : 8;
        pat.chords = generateChords(cfg, &pat, respectLocks);
        pat.keysEvents = generateKeysEvents(cfg, pat.chords);
        pat.guitarEvents = generateGuitarEvents(cfg, pat.chords);
        pat.bassEvents = generateBassEvents(cfg, pat.chords, pat.drumGrid);
    }

    void swapSingleChord(const PatternConfig& cfg, FullPattern& pat, int idx) {
        if (idx < 0 || idx >= static_cast<int>(pat.chords.size()) || pat.chords[static_cast<size_t>(idx)].locked)
            return;
        auto pool = getScaleChordPool(cfg.scale);
        const std::string prevLabel = pat.chords[static_cast<size_t>(idx)].label;
        ChordBar picked = pat.chords[static_cast<size_t>(idx)];
        for (int tries = 0; tries < 8 && !pool.empty(); ++tries) {
            const auto& spec = pool[static_cast<size_t>(randInt(0, static_cast<int>(pool.size()) - 1))];
            auto cand = buildChordFromSpec(cfg.key, spec.semi, spec.q, cfg.spice);
            if (cand.label != prevLabel) {
                picked = std::move(cand);
                break;
            }
        }
        pat.chords[static_cast<size_t>(idx)] = std::move(picked);
        voiceLead(pat.chords);
        pat.keysEvents = generateKeysEvents(cfg, pat.chords);
        pat.guitarEvents = generateGuitarEvents(cfg, pat.chords);
        pat.bassEvents = generateBassEvents(cfg, pat.chords, pat.drumGrid);
    }

    void regenerateKeys(const PatternConfig& cfg, FullPattern& pat) {
        pat.keysEvents = generateKeysEvents(cfg, pat.chords);
    }

    void regenerateGuitar(const PatternConfig& cfg, FullPattern& pat) {
        pat.guitarEvents = generateGuitarEvents(cfg, pat.chords);
    }

    void regenerateBass(const PatternConfig& cfg, FullPattern& pat) {
        pat.bassEvents = generateBassEvents(cfg, pat.chords, pat.drumGrid);
    }

    void regenerateDrums(const PatternConfig& cfg, FullPattern& pat) {
        pat.drumGrid = generateDrumGrid(cfg);
        pat.bassEvents = generateBassEvents(cfg, pat.chords, pat.drumGrid);
    }

private:
    struct ChordSpec { int semi; const char* q; };
    std::mt19937 rng_;

    float randFloat(float lo, float hi) {
        std::uniform_real_distribution<float> dist(lo, hi);
        return dist(rng_);
    }

    int randInt(int lo, int hi) {
        std::uniform_int_distribution<int> dist(lo, hi);
        return dist(rng_);
    }

    // Pre-validated, studio-grade piano/synth voicings — ZERO 1-semitone crunches!
    static std::vector<std::vector<int>> getVoicingShapes(const std::string& q) {
        if (q == "maj7") {
            return { { 0, 7, 11, 16 }, { 0, 4, 7, 11 }, { 4, 7, 11, 16 } };
        }
        if (q == "maj9") {
            return { { 0, 7, 11, 14, 16 }, { 0, 4, 11, 14 }, { 4, 7, 11, 14, 19 } };
        }
        if (q == "6/9") {
            return { { 0, 4, 9, 14, 19 }, { 0, 7, 9, 14, 16 }, { 4, 9, 14, 19 } };
        }
        if (q == "m7") {
            return { { 0, 7, 10, 15 }, { 0, 3, 7, 10 }, { 3, 7, 10, 15 } };
        }
        if (q == "m9") {
            return { { 0, 3, 7, 10, 14 }, { 0, 7, 10, 14, 19 }, { 3, 7, 10, 14 } };
        }
        if (q == "m11") {
            return { { 0, 3, 10, 14, 17 }, { 0, 7, 10, 14, 17 }, { 3, 10, 14, 17 } };
        }
        if (q == "9sus4") {
            return { { 0, 5, 7, 10, 14 }, { 0, 7, 10, 14, 17 }, { 5, 10, 14, 19 } };
        }
        if (q == "13") {
            return { { 0, 10, 14, 16, 21 }, { 4, 10, 14, 21 }, { 0, 4, 10, 14, 21 } };
        }
        if (q == "9") {
            return { { 0, 4, 10, 14 }, { 0, 10, 14, 16 }, { 4, 7, 10, 14 } };
        }
        if (q == "7") {
            return { { 0, 4, 7, 10 }, { 0, 10, 16, 19 }, { 4, 7, 10, 12 } };
        }
        if (q == "add9") {
            return { { 0, 7, 14, 16 }, { 0, 4, 7, 14 }, { 4, 7, 14, 19 } };
        }
        if (q == "m(add9)") {
            return { { 0, 7, 14, 15 }, { 0, 3, 7, 14 }, { 3, 7, 14, 19 } };
        }
        if (q == "m7b5") {
            return { { 0, 6, 10, 15 }, { 0, 3, 6, 10 }, { 3, 6, 10, 15 } };
        }
        return { { 0, 2, 7, 12 }, { 0, 7, 14, 19 }, { 0, 7, 12, 14 } };
    }

    // Mathematical clash guard: guarantees ZERO accidental 1-semitone clusters EVER!
    static std::vector<int> sanitizeVoicing(std::vector<int> notes) {
        std::sort(notes.begin(), notes.end());
        notes.erase(std::unique(notes.begin(), notes.end()), notes.end());

        if (!notes.empty()) {
            float avg = 0.0f;
            for (int n : notes) avg += static_cast<float>(n);
            avg /= static_cast<float>(notes.size());
            while (avg < 55.0f) { for (int& n : notes) n += 12; avg += 12.0f; }
            while (avg > 69.0f) { for (int& n : notes) n -= 12; avg -= 12.0f; }
        }

        for (size_t i = 0; i + 1 < notes.size();) {
            if (notes[i + 1] - notes[i] == 1) {
                if (notes[i + 1] + 12 <= 82) {
                    notes[i + 1] += 12;
                    std::sort(notes.begin(), notes.end());
                    i = 0;
                    continue;
                } else {
                    notes.erase(notes.begin() + static_cast<ptrdiff_t>(i + 1));
                    continue;
                }
            }
            ++i;
        }
        return notes;
    }

    // Curated, emotionally rich 8-bar progressions across ALL 14 scales & 7 Expansion Packs!
    static std::vector<std::vector<ChordSpec>> getScaleProgressions(int scaleId) {
        switch (scaleId) {
            case SCALE_BOSSA_MAJ:
                return {
                    { {0,"maj9"}, {0,"6/9"}, {2,"13"}, {2,"9"}, {2,"m9"}, {7,"13"}, {0,"maj9"}, {7,"9sus4"} },
                    { {0,"maj9"}, {9,"m9"}, {2,"m9"}, {7,"13"}, {5,"maj9"}, {5,"m9"}, {4,"m7"}, {7,"9sus4"} },
                    { {5,"maj9"}, {7,"13"}, {4,"m9"}, {9,"m9"}, {2,"m9"}, {7,"13"}, {0,"6/9"}, {2,"m9"} }
                };
            case SCALE_BOSSA_MIN:
                return {
                    { {0,"m9"}, {0,"m11"}, {5,"m9"}, {5,"m11"}, {2,"m7b5"}, {7,"9sus4"}, {0,"m9"}, {7,"13"} },
                    { {0,"m9"}, {8,"maj9"}, {5,"m9"}, {10,"13"}, {3,"maj9"}, {8,"6/9"}, {2,"m7b5"}, {7,"9sus4"} }
                };
            case SCALE_CITYPOP:
                return {
                    { {5,"maj9"}, {7,"9sus4"}, {4,"m9"}, {9,"m9"}, {2,"m9"}, {7,"13"}, {0,"maj9"}, {0,"6/9"} },
                    { {5,"maj9"}, {7,"13"}, {9,"m9"}, {4,"m9"}, {5,"maj9"}, {5,"m9"}, {4,"m9"}, {7,"9sus4"} },
                    { {2,"m9"}, {7,"13"}, {0,"maj9"}, {9,"m9"}, {5,"maj9"}, {7,"9sus4"}, {4,"m9"}, {9,"m11"} }
                };
            case SCALE_KYOTO:
                return {
                    { {5,"maj9"}, {7,"sus2"}, {9,"m11"}, {4,"m9"}, {5,"6/9"}, {0,"maj9"}, {2,"m9"}, {7,"sus2"} },
                    { {9,"m11"}, {5,"maj9"}, {0,"6/9"}, {7,"sus2"}, {2,"m9"}, {4,"m7"}, {5,"maj9"}, {7,"9sus4"} }
                };
            case SCALE_MEDIEVAL:
                return {
                    { {0,"m7"}, {10,"sus2"}, {8,"maj7"}, {7,"m7"}, {0,"m9"}, {5,"sus2"}, {10,"6/9"}, {7,"sus2"} },
                    { {0,"m9"}, {3,"maj7"}, {10,"sus2"}, {5,"m7"}, {0,"m7"}, {10,"maj7"}, {8,"maj7"}, {7,"m7"} }
                };
            case SCALE_AFRO_HOUSE:
                return {
                    // Hypnotic Tulum / Black Coffee / Keinemusik lush organic house
                    { {0,"m11"}, {0,"m9"}, {8,"maj9"}, {10,"9sus4"}, {0,"m11"}, {5,"m9"}, {8,"maj9"}, {7,"m7"} },
                    { {0,"m9"}, {3,"maj9"}, {10,"6/9"}, {5,"m11"}, {0,"m9"}, {8,"maj9"}, {10,"9sus4"}, {0,"m11"} },
                    { {5,"m11"}, {0,"m9"}, {8,"maj9"}, {10,"sus2"}, {5,"m9"}, {3,"maj9"}, {10,"9sus4"}, {0,"m9"} }
                };
            case SCALE_NEOSOUL_GOSPEL:
                return {
                    // Robert Glasper / Erykah Badu / D'Angelo velvety passing-chord progressions
                    { {5,"maj9"}, {4,"m9"}, {2,"m11"}, {7,"13"}, {0,"maj9"}, {9,"m11"}, {2,"m9"}, {7,"9sus4"} },
                    { {2,"m11"}, {7,"13"}, {4,"m9"}, {9,"m11"}, {5,"maj9"}, {10,"13"}, {4,"m9"}, {7,"9sus4"} },
                    { {0,"m11"}, {5,"9"}, {8,"maj9"}, {10,"13"}, {3,"maj9"}, {5,"m11"}, {2,"m9"}, {7,"9sus4"} }
                };
            case SCALE_SYNTHWAVE_80S:
                return {
                    // Iconic 80s Outrun / Midnight / Kavinsky neon nostalgia
                    { {0,"m9"}, {8,"maj9"}, {3,"add9"}, {10,"sus2"}, {5,"m9"}, {8,"maj9"}, {10,"9sus4"}, {0,"m9"} },
                    { {8,"maj9"}, {10,"add9"}, {0,"m9"}, {0,"m11"}, {8,"maj9"}, {10,"sus2"}, {3,"maj9"}, {7,"m7"} },
                    { {0,"m9"}, {5,"m9"}, {8,"maj9"}, {10,"sus2"}, {0,"m9"}, {3,"maj9"}, {5,"m9"}, {10,"9sus4"} }
                };
            case SCALE_DARK_TRAP:
                return {
                    // Moody Metro Boomin / Drake / Cloud Melodic Trap (clean, hypnotic, zero cheese!)
                    { {0,"m9"}, {0,"m7"}, {8,"maj7"}, {7,"m7"}, {0,"m9"}, {5,"m9"}, {8,"maj7"}, {10,"sus2"} },
                    { {0,"m7"}, {8,"maj9"}, {5,"m9"}, {7,"m7"}, {0,"m9"}, {8,"maj7"}, {3,"maj7"}, {7,"m7"} },
                    { {0,"m9"}, {10,"sus2"}, {8,"maj9"}, {5,"m9"}, {0,"m7"}, {8,"maj7"}, {5,"m7"}, {7,"m7"} }
                };
            case SCALE_MINOR:
                return {
                    { {0,"m9"}, {8,"maj9"}, {3,"maj9"}, {10,"9sus4"}, {5,"m9"}, {8,"maj9"}, {7,"m7"}, {0,"m11"} },
                    { {0,"m11"}, {5,"m9"}, {8,"maj9"}, {7,"m7"}, {0,"m9"}, {3,"maj9"}, {5,"m9"}, {10,"9sus4"} },
                    { {8,"maj9"}, {10,"9sus4"}, {0,"m9"}, {3,"maj9"}, {5,"m9"}, {10,"13"}, {8,"maj9"}, {7,"m7"} }
                };
            case SCALE_MAJOR:
                return {
                    { {2,"m9"}, {7,"13"}, {0,"maj9"}, {9,"m9"}, {5,"maj9"}, {4,"m9"}, {2,"m9"}, {7,"9sus4"} },
                    { {0,"maj9"}, {9,"m9"}, {5,"maj9"}, {7,"9sus4"}, {4,"m9"}, {9,"m11"}, {2,"m9"}, {7,"13"} },
                    { {5,"maj9"}, {4,"m9"}, {2,"m9"}, {0,"maj9"}, {9,"m9"}, {5,"6/9"}, {2,"m9"}, {7,"9sus4"} }
                };
            case SCALE_LYDIAN:
                return {
                    { {0,"maj9"}, {2,"6/9"}, {0,"maj9"}, {11,"m7"}, {0,"maj9"}, {2,"9sus4"}, {9,"m9"}, {0,"6/9"} },
                    { {0,"maj9"}, {7,"maj9"}, {2,"6/9"}, {9,"m9"}, {0,"maj9"}, {4,"m9"}, {2,"sus2"}, {0,"maj9"} }
                };
            case SCALE_MIXOLYDIAN:
                return {
                    { {0,"6/9"}, {10,"maj9"}, {5,"maj9"}, {0,"6/9"}, {2,"m9"}, {10,"maj9"}, {5,"maj9"}, {7,"9sus4"} },
                    { {0,"9sus4"}, {5,"maj9"}, {10,"maj9"}, {7,"m7"}, {0,"6/9"}, {9,"m7"}, {5,"maj9"}, {10,"6/9"} }
                };
            case SCALE_DORIAN:
            default:
                return {
                    { {0,"m9"}, {5,"13"}, {0,"m11"}, {10,"maj9"}, {5,"9"}, {3,"maj9"}, {2,"m9"}, {7,"9sus4"} },
                    { {0,"m9"}, {9,"m7"}, {5,"13"}, {10,"maj9"}, {0,"m11"}, {3,"maj9"}, {5,"9"}, {7,"9sus4"} },
                    { {2,"m9"}, {7,"13"}, {0,"m9"}, {5,"13"}, {3,"maj9"}, {5,"9"}, {2,"m9"}, {10,"maj9"} }
                };
        }
    }

    static std::vector<ChordSpec> getScaleChordPool(int scaleId) {
        auto progs = getScaleProgressions(scaleId);
        std::vector<ChordSpec> pool;
        for (const auto& p : progs)
            for (const auto& c : p)
                pool.push_back(c);
        return pool;
    }

    static std::string adjustQualityForSpice(const std::string& rawQ, float spice) {
        std::string q = rawQ;
        if (spice < 28.0f) {
            if (q == "maj9" || q == "6/9") q = "maj7";
            else if (q == "m9" || q == "m11") q = "m7";
            else if (q == "13" || q == "9") q = "7";
        } else if (spice > 82.0f && q == "m9") {
            q = "m11";
        } else if (spice > 82.0f && q == "maj7") {
            q = "maj9";
        }
        return q;
    }

    static ChordBar buildChordFromSpec(int keyPc, int semiOffset, const std::string& rawQ, float spice, int shapeIdx = 0) {
        std::string q = adjustQualityForSpice(rawQ, spice);
        int rootPc = ((keyPc + semiOffset) % 12 + 12) % 12;

        auto shapes = getVoicingShapes(q);
        const auto& shape = shapes[static_cast<size_t>(std::clamp(shapeIdx, 0, static_cast<int>(shapes.size()) - 1))];

        std::vector<int> voiced;
        int baseOct = (rootPc >= 7) ? 48 : 52;
        int baseRoot = (baseOct / 12) * 12 + rootPc;
        for (int iv : shape) voiced.push_back(baseRoot + iv);
        voiced = sanitizeVoicing(std::move(voiced));

        int bass = 36 + rootPc;
        if (bass > 47) bass -= 12;
        if (bass < 33) bass += 12;

        ChordBar cb;
        cb.rootPc = rootPc;
        cb.quality = q;
        cb.label = std::string(kNoteNames[static_cast<size_t>(rootPc)]) + q;
        cb.notes = std::move(voiced);
        cb.bassNote = bass;
        cb.locked = false;
        return cb;
    }

    static void voiceLead(std::vector<ChordBar>& chords) {
        auto avgNote = [](const std::vector<int>& v) {
            if (v.empty()) return 62.0f;
            float s = 0.0f;
            for (int n : v) s += static_cast<float>(n);
            return s / static_cast<float>(v.size());
        };

        for (size_t i = 1; i < chords.size(); ++i) {
            auto& cur = chords[i];
            if (cur.locked || cur.notes.empty() || chords[i - 1].notes.empty()) continue;

            const auto& prevNotes = chords[i - 1].notes;
            float prevAvg = avgNote(prevNotes);
            int prevTop = prevNotes.back();

            auto shapes = getVoicingShapes(cur.quality);
            std::vector<int> bestNotes = cur.notes;
            float bestCost = 1e9f;

            for (const auto& shape : shapes) {
                for (int baseMidi : { 48 + cur.rootPc, 60 + cur.rootPc }) {
                    std::vector<int> cand;
                    for (int iv : shape) cand.push_back(baseMidi + iv);
                    cand = sanitizeVoicing(std::move(cand));
                    if (cand.empty()) continue;

                    float cAvg = avgNote(cand);
                    int cTop = cand.back();
                    float cost = std::abs(cAvg - prevAvg) * 1.4f
                               + std::abs(static_cast<float>(cTop - prevTop)) * 0.8f
                               + std::abs(cAvg - 62.0f) * 0.25f;
                    if (cost < bestCost) {
                        bestCost = cost;
                        bestNotes = std::move(cand);
                    }
                }
            }
            cur.notes = std::move(bestNotes);
        }
    }

    std::vector<ChordBar> generateChords(const PatternConfig& cfg, const FullPattern* existing, bool respectLocks) {
        int nBars = (cfg.bars == 4 || cfg.bars == 8 || cfg.bars == 16) ? cfg.bars : 8;
        std::vector<ChordBar> res;
        res.reserve(static_cast<size_t>(nBars));

        auto progs = getScaleProgressions(cfg.scale);
        int idxA = randInt(0, static_cast<int>(progs.size()) - 1);
        int idxB = (progs.size() > 1) ? ((idxA + 1) % static_cast<int>(progs.size())) : idxA;
        const auto& tA = progs[static_cast<size_t>(idxA)];
        const auto& tB = progs[static_cast<size_t>(idxB)];

        for (int i = 0; i < nBars; ++i) {
            if (respectLocks && existing && i < static_cast<int>(existing->chords.size()) && existing->chords[static_cast<size_t>(i)].locked) {
                res.push_back(existing->chords[static_cast<size_t>(i)]);
            } else {
                const auto& spec = (i < 8) ? tA[static_cast<size_t>(i) % tA.size()]
                                           : tB[static_cast<size_t>(i) % tB.size()];
                res.push_back(buildChordFromSpec(cfg.key, spec.semi, spec.q, cfg.spice));
            }
        }

        // Smooth musical turnaround (V13 or V9sus4 — skip on dark trap / medieval / lydian to preserve vibe!)
        if (cfg.turnarounds && nBars >= 4
            && cfg.scale != SCALE_MEDIEVAL && cfg.scale != SCALE_LYDIAN && cfg.scale != SCALE_DARK_TRAP)
        {
            size_t last = static_cast<size_t>(nBars - 1);
            if (!res[last].locked && randFloat(0.f, 1.f) < 0.62f) {
                int targetPc = res[0].rootPc;
                int domSemi = ((targetPc + 7 - cfg.key) % 12 + 12) % 12;
                const char* turnQ = (cfg.scale == SCALE_BOSSA_MAJ || cfg.scale == SCALE_MAJOR || cfg.scale == SCALE_NEOSOUL_GOSPEL)
                    ? "13" : "9sus4";
                res[last] = buildChordFromSpec(cfg.key, domSemi, turnQ, cfg.spice);
            }
        }

        voiceLead(res);
        return res;
    }

    std::vector<NoteEvent> generateKeysEvents(const PatternConfig& cfg, const std::vector<ChordBar>& chords) {
        std::vector<NoteEvent> ev;

        // Special 80s Synthwave / Melodic House rolling 8th-note arpeggiator!
        if (cfg.keysRhythm == KRHY_SYNTH_ARP) {
            for (int bar = 0; bar < static_cast<int>(chords.size()); ++bar) {
                const auto& ch = chords[static_cast<size_t>(bar)];
                if (ch.notes.empty()) continue;
                // Warm sustained pad root/5th on beat 1 + shimmering 8th-note chord arp!
                ev.push_back({ bar, 0, ch.notes.front(), 0.62f, 14.5f, 0.0f });
                if (ch.notes.size() > 1) ev.push_back({ bar, 0, ch.notes[1], 0.56f, 14.5f, 4.0f });
                for (int i = 0; i < 8; ++i) {
                    size_t ni = static_cast<size_t>(i) % ch.notes.size();
                    int m = ch.notes[ni] + ((i >= static_cast<int>(ch.notes.size())) ? 12 : 0);
                    if (m > 84) m -= 12;
                    float v = ((i % 2 == 0) ? 0.72f : 0.54f) * randFloat(0.92f, 1.06f);
                    ev.push_back({ bar, i * 2, m, std::clamp(v, 0.1f, 1.0f), 1.75f, randFloat(-1.5f, 2.5f) });
                }
            }
            return ev;
        }

        struct Hit { int s; float dur; float vel; };
        std::vector<Hit> hits;
        switch (cfg.keysRhythm) {
            case KRHY_BOSSA:       hits = { {0, 5.5f, 0.72f}, {6, 5.5f, 0.56f}, {12, 3.5f, 0.52f} }; break;
            case KRHY_SKANK:       hits = { {2, 1.1f, 0.68f}, {6, 1.1f, 0.66f}, {10, 1.1f, 0.68f}, {14, 1.1f, 0.64f} }; break;
            case KRHY_LAZY:        hits = { {0, 9.5f, 0.74f}, {10, 5.2f, 0.54f} }; break;
            case KRHY_CHOP:        hits = { {0, 3.0f, 0.76f}, {6, 2.2f, 0.60f}, {10, 3.2f, 0.66f} }; break;
            case KRHY_HOUSE_STABS: hits = { {0, 2.4f, 0.78f}, {3, 2.0f, 0.64f}, {6, 2.6f, 0.72f}, {11, 2.0f, 0.58f}, {14, 1.8f, 0.64f} }; break;
            case KRHY_LIQUID_FLOAT:hits = { {0, 6.2f, 0.72f}, {6, 4.2f, 0.58f}, {11, 4.2f, 0.62f} }; break;
            case KRHY_SUSTAINED:
            default:               hits = { {0, 14.8f, 0.74f} }; break;
        }

        for (int bar = 0; bar < static_cast<int>(chords.size()); ++bar) {
            const auto& ch = chords[static_cast<size_t>(bar)];
            for (const auto& h : hits) {
                for (size_t ni = 0; ni < ch.notes.size(); ++ni) {
                    float v = (ni + 1 == ch.notes.size() ? h.vel * 1.06f : h.vel) * randFloat(0.92f, 1.05f);
                    ev.push_back({ bar, h.s, ch.notes[ni], std::clamp(v, 0.1f, 1.0f), h.dur,
                                   static_cast<float>(ni) * cfg.strumMs + randFloat(-2.0f, 4.0f) });
                }
            }
        }
        return ev;
    }

    static std::vector<int> makeGuitarVoicing(const ChordBar& ch) {
        std::vector<int> gNotes;
        for (int n : ch.notes) {
            int g = n;
            while (g < 52) g += 12;
            while (g > 76) g -= 12;
            gNotes.push_back(g);
        }
        gNotes = sanitizeVoicing(std::move(gNotes));
        if (gNotes.size() > 4) gNotes.resize(4);
        return gNotes;
    }

    std::vector<NoteEvent> generateGuitarEvents(const PatternConfig& cfg, const std::vector<ChordBar>& chords) {
        std::vector<NoteEvent> ev;
        for (int bar = 0; bar < static_cast<int>(chords.size()); ++bar) {
            auto gNotes = makeGuitarVoicing(chords[static_cast<size_t>(bar)]);
            if (gNotes.empty()) continue;

            if (cfg.guitarMode == GMODE_FUNK_CHANK) {
                // Iconic Nile Rodgers / Chic / Nu-Disco crisp 16th-note syncopated funk guitar!
                const std::array<std::pair<int, float>, 7> chanks = {{
                    {0, 0.72f}, {2, 0.42f}, {3, 0.68f}, {6, 0.64f}, {10, 0.74f}, {12, 0.48f}, {14, 0.66f}
                }};
                for (const auto& [st, vel] : chanks) {
                    for (size_t ni = 0; ni < gNotes.size(); ++ni) {
                        ev.push_back({ bar, st, gNotes[ni], vel * randFloat(0.92f, 1.08f), 0.75f,
                                       static_cast<float>(ni) * 5.0f });
                    }
                }
            } else if (cfg.guitarMode == GMODE_BOSSA) {
                const int steps[5] = { 0, 3, 6, 10, 12 };
                for (int idx = 0; idx < 5; ++idx) {
                    float baseV = (idx == 0 || idx == 2) ? 0.68f : 0.52f;
                    float dur = (idx == 0 || idx == 2) ? 2.6f : 1.8f;
                    for (size_t ni = 0; ni < gNotes.size(); ++ni) {
                        ev.push_back({ bar, steps[idx], gNotes[ni], baseV * randFloat(0.9f, 1.08f),
                                       dur, static_cast<float>(ni) * 14.0f });
                    }
                }
            } else if (cfg.guitarMode == GMODE_SKANK) {
                for (int st : { 2, 6, 10, 14 }) {
                    for (size_t ni = 0; ni < gNotes.size(); ++ni) {
                        ev.push_back({ bar, st, gNotes[ni], 0.66f * randFloat(0.9f, 1.06f), 0.9f,
                                       static_cast<float>(ni) * 7.0f });
                    }
                }
            } else if (cfg.guitarMode == GMODE_FINGERPICK) {
                const int arp[8] = { 0, 1, 2, 3, 1, 2, 3, 2 };
                for (int i = 0; i < 8; ++i) {
                    int n = gNotes[static_cast<size_t>(arp[i]) % gNotes.size()];
                    ev.push_back({ bar, i * 2, n, ((i % 4 == 0) ? 0.72f : 0.54f) * randFloat(0.9f, 1.06f),
                                   2.5f, randFloat(0.0f, 6.0f) });
                }
            } else if (cfg.guitarMode == GMODE_STRUM) {
                for (int st : { 0, 6, 10 }) {
                    float bv = (st == 0) ? 0.70f : 0.54f;
                    for (size_t ni = 0; ni < gNotes.size(); ++ni) {
                        ev.push_back({ bar, st, gNotes[ni], bv * randFloat(0.9f, 1.06f),
                                       (st == 0 ? 5.2f : 3.4f), static_cast<float>(ni) * 18.0f });
                    }
                }
            } else if (cfg.guitarMode == GMODE_RESPONSE) {
                for (size_t ni = 0; ni < gNotes.size(); ++ni) {
                    ev.push_back({ bar, 8, gNotes[ni], 0.62f * randFloat(0.92f, 1.05f),
                                   6.0f, static_cast<float>(ni) * 15.0f });
                }
            } else { // GMODE_LICKS
                int top = gNotes.back();
                int mid = gNotes[static_cast<size_t>(std::max(0, static_cast<int>(gNotes.size()) - 2))];
                ev.push_back({ bar, 4, top, 0.66f, 2.2f, 5.0f });
                if (randFloat(0.f, 1.f) < 0.78f) ev.push_back({ bar, 7, mid, 0.56f, 1.8f, 3.0f });
                if (randFloat(0.f, 1.f) < 0.85f) ev.push_back({ bar, 10, top, 0.72f, 2.8f, 6.0f });
                if (randFloat(0.f, 1.f) < 0.65f) ev.push_back({ bar, 13, gNotes[0] + 12, 0.54f, 2.0f, 4.0f });
            }
        }
        return ev;
    }

    std::vector<NoteEvent> generateBassEvents(
        const PatternConfig& cfg,
        const std::vector<ChordBar>& chords,
        const std::array<std::array<float, 16>, kNumDrumLanes>& drumGrid)
    {
        std::vector<NoteEvent> ev;
        const auto& kicks = drumGrid[0];

        for (int bar = 0; bar < static_cast<int>(chords.size()); ++bar) {
            int root = chords[static_cast<size_t>(bar)].bassNote;
            int fifth = (root + 7 <= 55) ? (root + 7) : (root - 5);
            int oct = (root + 12 <= 58) ? (root + 12) : root;
            int nextRoot = chords[static_cast<size_t>(bar + 1) % chords.size()].bassNote;

            if (cfg.bassStyle == BSTYLE_AFRO_LOG) {
                // Iconic Amapiano / Afro House syncopated rolling log-drum bass!
                ev.push_back({ bar, 0, root, 0.88f, 2.4f, 0.0f });
                ev.push_back({ bar, 3, root, 0.72f, 1.6f, 0.0f });
                ev.push_back({ bar, 6, fifth, 0.80f, 2.2f, 0.0f });
                ev.push_back({ bar, 10, root, 0.84f, 2.0f, 0.0f });
                ev.push_back({ bar, 13, oct, 0.68f, 1.4f, 0.0f });
                ev.push_back({ bar, 14, fifth, 0.76f, 1.6f, 0.0f });
            } else if (cfg.bassStyle == BSTYLE_SYNTH_8THS) {
                // Classic 80s Outrun / Synthwave driving pumping 8th-note bass!
                for (int s = 0; s < 16; s += 2) {
                    int n = (s == 14) ? fifth : ((s % 4 == 2) ? oct : root);
                    float v = (s % 4 == 0) ? 0.86f : 0.72f;
                    ev.push_back({ bar, s, n, v, 1.7f, 0.0f });
                }
            } else if (cfg.bassStyle == BSTYLE_TRAP_808) {
                // Modern Trap 808 Sub Glide & Liquid DnB sustained rolling sub!
                ev.push_back({ bar, 0, root, 0.92f, 5.5f, 0.0f });
                ev.push_back({ bar, 6, root, 0.76f, 3.2f, 0.0f });
                ev.push_back({ bar, 10, fifth, 0.86f, 3.6f, 0.0f });
                if (randFloat(0.f, 1.f) < 0.60f)
                    ev.push_back({ bar, 14, oct, 0.78f, 1.8f, 0.0f });
            } else if (cfg.bassStyle == BSTYLE_BOSSA) {
                ev.push_back({ bar, 0, root, 0.84f, 5.5f, 0.0f });
                ev.push_back({ bar, 6, fifth, 0.64f, 1.8f, 2.0f });
                ev.push_back({ bar, 8, fifth, 0.76f, 5.5f, 0.0f });
                ev.push_back({ bar, 14, (randFloat(0.f, 1.f) < 0.65f ? nextRoot - 1 : root), 0.62f, 1.8f, 2.0f });
            } else if (cfg.bassStyle == BSTYLE_HOUSE) {
                ev.push_back({ bar, 0, root, 0.86f, 2.2f, 0.0f });
                ev.push_back({ bar, 3, oct, 0.68f, 1.8f, 0.0f });
                ev.push_back({ bar, 6, root, 0.78f, 2.0f, 0.0f });
                ev.push_back({ bar, 10, oct, 0.72f, 2.0f, 0.0f });
                ev.push_back({ bar, 14, fifth, 0.72f, 1.8f, 0.0f });
            } else if (cfg.bassStyle == BSTYLE_DUB) {
                ev.push_back({ bar, 0, root, 0.88f, 4.5f, 0.0f });
                ev.push_back({ bar, 6, root, 0.66f, 1.8f, 0.0f });
                ev.push_back({ bar, 10, fifth, 0.76f, 3.2f, 0.0f });
            } else if (cfg.bassStyle == BSTYLE_ROOT) {
                ev.push_back({ bar, 0, root, 0.82f, 14.5f, 0.0f });
            } else if (cfg.bassStyle == BSTYLE_ROOT5) {
                ev.push_back({ bar, 0, root, 0.84f, 7.2f, 0.0f });
                ev.push_back({ bar, 8, fifth, 0.74f, 6.8f, 0.0f });
            } else if (cfg.bassStyle == BSTYLE_WALKING) {
                int walk[4] = { root, root + 3, fifth, (nextRoot > root ? nextRoot - 1 : nextRoot + 1) };
                for (int i = 0; i < 4; ++i)
                    ev.push_back({ bar, i * 4, walk[i], (i == 0 ? 0.84f : 0.70f), 3.6f, 0.0f });
            } else { // BSTYLE_SYNC
                std::vector<int> ks;
                for (int s = 0; s < 16; ++s) if (kicks[static_cast<size_t>(s)] > 0.2f) ks.push_back(s);
                if (ks.empty()) ks = { 0, 10 };
                for (size_t idx = 0; idx < ks.size(); ++idx) {
                    int n = (idx == 0) ? root : ((idx == ks.size() - 1 && randFloat(0.f, 1.f) < 0.45f) ? fifth : root);
                    int nextS = (idx + 1 < ks.size()) ? ks[idx + 1] : 16;
                    float dur = std::max(1.5f, static_cast<float>(nextS - ks[idx]) - 0.5f);
                    ev.push_back({ bar, ks[idx], n, (idx == 0 ? 0.86f : 0.72f), dur, 0.0f });
                }
            }
        }
        return ev;
    }

    std::array<std::array<float, 16>, kNumDrumLanes> generateDrumGrid(const PatternConfig& cfg) {
        std::array<std::array<float, 16>, kNumDrumLanes> g{};
        const float foley = std::clamp(cfg.foleyDensity / 100.0f, 0.0f, 1.0f);

        switch (cfg.drumStyle) {
            case DSTYLE_AFRO_HOUSE:
                // 4-on-the-floor deep kick + hypnotic 16th shakers + syncopated afro congas/claves!
                for (int s : {0, 4, 8, 12}) g[0][static_cast<size_t>(s)] = 0.94f;
                for (int s = 0; s < 16; ++s) g[5][static_cast<size_t>(s)] = (s % 4 == 2) ? 0.62f : ((s % 2 == 0) ? 0.40f : 0.26f);
                g[2][0] = 0.56f; g[2][3] = 0.66f; g[2][6] = 0.60f; g[2][10] = 0.64f; g[2][12] = 0.52f;
                g[6][2] = 0.58f; g[6][7] = 0.68f; g[6][11] = 0.64f; g[6][14] = 0.72f;
                g[4][2] = 0.48f; g[4][10] = 0.50f;
                g[8][4] = 0.58f; g[8][12] = 0.64f;
                break;

            case DSTYLE_NEOSOUL_POCKET:
                // Deep drunken Erykah/Glasper pocket groove!
                g[0][0] = 0.90f; g[0][7] = 0.52f; g[0][10] = 0.82f;
                g[1][4] = 0.84f; g[1][12] = 0.86f; g[1][15] = 0.26f;
                g[2][4] = 0.46f; g[2][12] = 0.50f;
                for (int s = 0; s < 16; s += 2) g[3][static_cast<size_t>(s)] = (s % 4 == 0) ? 0.66f : 0.38f;
                g[4][14] = 0.44f; g[8][4] = 0.36f; g[8][12] = 0.40f;
                break;

            case DSTYLE_UKG_2STEP:
                // Authentic London UK Garage 2-Step skippy syncopation!
                g[0][0] = 0.94f; g[0][10] = 0.86f;
                g[1][4] = 0.90f; g[1][12] = 0.92f;
                g[2][7] = 0.52f; g[2][15] = 0.56f; // classic 2-step skip ghost rim!
                g[3][2] = 0.74f; g[3][3] = 0.42f; g[3][6] = 0.66f; g[3][10] = 0.72f; g[3][11] = 0.44f; g[3][14] = 0.68f;
                g[4][2] = 0.48f; g[4][14] = 0.52f;
                g[5][0] = 0.34f; g[5][6] = 0.38f; g[5][14] = 0.40f;
                break;

            case DSTYLE_LIQUID_DNB:
                // Authentic 172 BPM Hospital Liquid DnB rolling breakbeat!
                g[0][0] = 0.96f; g[0][10] = 0.92f;
                g[1][4] = 0.94f; g[1][12] = 0.94f;
                g[1][7] = 0.34f; g[1][9] = 0.30f; g[1][15] = 0.36f; // classic rolling ghost snare!
                for (int s = 0; s < 16; s += 2) {
                    g[3][static_cast<size_t>(s)] = (s % 4 == 2) ? 0.72f : 0.54f;
                    g[7][static_cast<size_t>(s)] = (s % 4 == 0) ? 0.46f : 0.30f; // liquid ride!
                }
                g[5][3] = 0.32f; g[5][7] = 0.34f; g[5][11] = 0.32f; g[5][15] = 0.36f;
                break;

            case DSTYLE_SYNTHWAVE_80S:
                // Iconic 80s LinnDrum / Nu-Disco punchy 4/4 + big gated snare + disco open hats!
                for (int s : {0, 4, 8, 12}) g[0][static_cast<size_t>(s)] = 0.95f;
                g[1][4] = 0.94f; g[1][12] = 0.95f;
                g[8][4] = 0.66f; g[8][12] = 0.68f; // layered 80s clap + gated snare!
                for (int s = 0; s < 16; s += 2) g[3][static_cast<size_t>(s)] = (s % 4 == 0) ? 0.60f : 0.44f;
                for (int s : {2, 6, 10, 14}) g[4][static_cast<size_t>(s)] = 0.56f;
                g[9][14] = 0.42f; // 80s cowbell/perc accent!
                break;

            case DSTYLE_MELODIC_TRAP:
                // Authentic Modern Melodic Trap (half-time snare on 8, rapid hi-hat rolls on 12-15!)
                g[0][0] = 0.96f; g[0][6] = 0.72f; g[0][10] = 0.90f;
                g[1][8] = 0.95f; // half-time trap snare on beat 3!
                g[8][8] = 0.78f; // crisp layered trap clap!
                // 8th-note hats + rapid 16th trap rolls!
                for (int s = 0; s < 16; s += 2) g[3][static_cast<size_t>(s)] = (s % 4 == 0) ? 0.78f : 0.58f;
                g[3][5] = 0.48f; g[3][13] = 0.56f; g[3][14] = 0.68f; g[3][15] = 0.50f; // trap hi-hat roll!
                g[4][2] = 0.52f;
                g[2][11] = 0.48f;
                break;

            case DSTYLE_BOSSA:
                g[0][0] = 0.86f; g[0][6] = 0.54f; g[0][8] = 0.78f; g[0][14] = 0.50f;
                g[2][0] = 0.66f; g[2][3] = 0.68f; g[2][6] = 0.62f; g[2][10] = 0.66f; g[2][12] = 0.60f;
                for (int s = 0; s < 16; ++s) g[5][static_cast<size_t>(s)] = (s % 4 == 0) ? 0.44f : ((s % 2 == 0) ? 0.28f : 0.18f);
                g[3][2] = 0.28f; g[3][6] = 0.28f; g[3][10] = 0.28f; g[3][14] = 0.30f;
                g[6][4] = 0.42f; g[6][11] = 0.52f; g[6][15] = 0.38f;
                g[7][4] = 0.26f; g[7][12] = 0.26f;
                break;
            case DSTYLE_LOFIHOUSE:
                for (int s : {0, 4, 8, 12}) g[0][static_cast<size_t>(s)] = 0.94f;
                g[1][4] = 0.68f; g[1][12] = 0.72f;
                g[8][4] = 0.55f; g[8][12] = 0.60f;
                for (int s : {2, 6, 10, 14}) { g[4][static_cast<size_t>(s)] = 0.58f; g[5][static_cast<size_t>(s)] = 0.32f; }
                for (int s : {0, 3, 4, 7, 8, 11, 12, 15}) g[3][static_cast<size_t>(s)] = 0.34f;
                break;
            case DSTYLE_CITYPOP:
                g[0][0] = 0.92f; g[0][7] = 0.62f; g[0][10] = 0.84f;
                g[1][4] = 0.88f; g[1][12] = 0.90f; g[1][15] = 0.28f;
                for (int s = 0; s < 16; s += 2) g[3][static_cast<size_t>(s)] = (s % 4 == 0) ? 0.72f : 0.48f;
                g[4][14] = 0.56f; g[2][12] = 0.45f;
                break;
            case DSTYLE_DUB:
                g[0][0] = 0.45f; g[0][8] = 0.92f;
                g[2][8] = 0.86f; g[1][12] = 0.36f;
                for (int s = 0; s < 16; s += 2) g[3][static_cast<size_t>(s)] = (s % 4 == 2) ? 0.56f : 0.30f;
                for (int s : {2, 6, 10, 14}) g[5][static_cast<size_t>(s)] = 0.38f;
                g[6][3] = 0.48f; g[6][11] = 0.55f;
                break;
            case DSTYLE_MEDIEVAL:
                g[0][0] = 0.82f; g[0][10] = 0.68f;
                g[6][4] = 0.72f; g[6][6] = 0.46f; g[6][12] = 0.74f; g[6][14] = 0.50f;
                g[9][4] = 0.58f; g[9][12] = 0.58f;
                for (int s = 0; s < 16; s += 2) g[5][static_cast<size_t>(s)] = (s % 4 == 0) ? 0.42f : 0.24f;
                g[7][8] = 0.32f;
                break;
            case DSTYLE_BOOMBAP:
                g[0][0] = 0.95f; g[0][7] = 0.62f; g[0][10] = 0.88f;
                g[1][4] = 0.92f; g[1][12] = 0.92f; g[1][15] = 0.32f;
                for (int s = 0; s < 16; s += 2) g[3][static_cast<size_t>(s)] = (s % 4 == 0) ? 0.76f : 0.44f;
                g[4][14] = 0.52f; g[2][4] = 0.44f;
                break;
            case DSTYLE_FOLEY:
                g[0][0] = 0.78f; g[0][10] = 0.65f;
                g[2][4] = 0.68f; g[2][12] = 0.70f;
                g[8][4] = 0.65f; g[8][12] = 0.70f;
                for (int s = 0; s < 16; s += 2) g[5][static_cast<size_t>(s)] = (s % 4 == 0) ? 0.36f : 0.20f;
                g[9][2] = 0.50f; g[9][14] = 0.56f; g[10][6] = 0.52f; g[11][15] = 0.48f;
                break;
            case DSTYLE_SLEEPY:
                g[0][0] = 0.76f; g[0][10] = 0.62f;
                g[2][4] = 0.60f; g[2][12] = 0.64f;
                g[7][4] = 0.42f; g[7][12] = 0.42f;
                for (int s = 0; s < 16; s += 2) g[3][static_cast<size_t>(s)] = 0.34f;
                break;
            case DSTYLE_HALFTIME:
                g[0][0] = 0.76f; g[0][10] = 0.56f;
                g[2][8] = 0.64f; g[7][8] = 0.42f;
                g[5][0] = 0.28f; g[5][4] = 0.26f; g[5][8] = 0.28f; g[5][12] = 0.26f;
                break;
            case DSTYLE_DILLA:
            default:
                g[0][0] = 0.92f; g[0][6] = 0.42f; g[0][10] = 0.84f;
                if (randFloat(0.f, 1.f) < 0.55f) g[0][13] = 0.56f;
                g[1][4] = 0.86f; g[1][12] = 0.88f;
                g[1][7] = 0.24f; g[1][15] = 0.26f;
                for (int s = 0; s < 16; s += 2) g[3][static_cast<size_t>(s)] = (s % 4 == 0) ? 0.68f : 0.40f;
                g[4][14] = 0.42f; g[5][2] = 0.30f; g[5][10] = 0.30f;
                break;
        }

        if (foley > 0.14f && cfg.drumStyle != DSTYLE_FOLEY && cfg.drumStyle != DSTYLE_MELODIC_TRAP && cfg.drumStyle != DSTYLE_SYNTHWAVE_80S) {
            if (randFloat(0.f, 1.f) < foley * 0.8f) {
                int st = (randFloat(0.f, 1.f) < 0.5f) ? 4 : 12;
                g[8][static_cast<size_t>(st)] = std::max(g[8][static_cast<size_t>(st)], 0.42f * foley);
            }
            if (randFloat(0.f, 1.f) < foley * 0.8f) {
                const int ws[3] = { 3, 9, 14 };
                int st = ws[randInt(0, 2)];
                g[9][static_cast<size_t>(st)] = std::max(g[9][static_cast<size_t>(st)], 0.48f * foley);
            }
            if (randFloat(0.f, 1.f) < foley * 0.7f) {
                const int ps[4] = { 2, 6, 11, 15 };
                g[10][static_cast<size_t>(ps[randInt(0, 3)])] = 0.44f * foley;
            }
            if (randFloat(0.f, 1.f) < foley * 0.6f) {
                const int cs[3] = { 7, 13, 15 };
                g[11][static_cast<size_t>(cs[randInt(0, 2)])] = 0.40f * foley;
            }
        }
        return g;
    }
};

} // namespace tapechord
