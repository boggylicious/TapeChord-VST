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
        if (idx < 0 || idx >= static_cast<int>(pat.chords.size()) || pat.chords[idx].locked)
            return;
        auto tmpls = getSpecialTemplates(cfg.scale);
        if (!tmpls.empty()) {
            const auto& t = tmpls[randInt(0, static_cast<int>(tmpls.size()) - 1)];
            const auto& spec = t[randInt(0, static_cast<int>(t.size()) - 1)];
            pat.chords[idx] = buildChordFromSpec(cfg.key, spec.semi, spec.q, cfg.spice);
        } else {
            pat.chords[idx] = buildDiatonicChord(cfg.key, cfg.scale, randInt(0, 6), cfg.spice);
        }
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

    static std::vector<int> getScaleIntervals(int scaleId) {
        switch (scaleId) {
            case SCALE_BOSSA_MAJ:
            case SCALE_CITYPOP:
            case SCALE_KYOTO:
            case SCALE_MAJOR:      return { 0, 2, 4, 5, 7, 9, 11 };
            case SCALE_BOSSA_MIN:
            case SCALE_MINOR:      return { 0, 2, 3, 5, 7, 8, 10 };
            case SCALE_LYDIAN:     return { 0, 2, 4, 6, 7, 9, 11 };
            case SCALE_MIXOLYDIAN: return { 0, 2, 4, 5, 7, 9, 10 };
            case SCALE_MEDIEVAL:
            case SCALE_DORIAN:
            default:               return { 0, 2, 3, 5, 7, 9, 10 };
        }
    }

    static std::vector<int> getChordIntervals(const std::string& q) {
        if (q == "maj7") return { 0, 4, 7, 11 };
        if (q == "maj9") return { 0, 4, 7, 11, 14 };
        if (q == "6/9")  return { 0, 4, 7, 9, 14 };
        if (q == "m7")   return { 0, 3, 7, 10 };
        if (q == "m9")   return { 0, 3, 7, 10, 14 };
        if (q == "m11")  return { 0, 3, 7, 10, 14, 17 };
        if (q == "7")    return { 0, 4, 7, 10 };
        if (q == "9")    return { 0, 4, 7, 10, 14 };
        if (q == "13")   return { 0, 4, 10, 14, 21 };
        if (q == "7b9")  return { 0, 4, 7, 10, 13 };
        if (q == "m7b5") return { 0, 3, 6, 10 };
        if (q == "sus2") return { 0, 2, 7, 10 };
        return { 0, 4, 7, 11 };
    }

    static std::vector<std::vector<ChordSpec>> getSpecialTemplates(int scaleId) {
        if (scaleId == SCALE_BOSSA_MAJ) {
            return {
                { {0,"maj9"}, {0,"6/9"}, {2,"13"}, {2,"9"}, {2,"m9"}, {7,"13"}, {0,"maj9"}, {1,"13"} },
                { {0,"maj9"}, {6,"m7b5"}, {5,"m9"}, {10,"13"}, {4,"m9"}, {9,"7b9"}, {2,"m9"}, {7,"13"} },
                { {0,"maj9"}, {9,"m9"}, {2,"m9"}, {7,"13"}, {5,"maj9"}, {5,"m9"}, {4,"m7"}, {1,"9"} }
            };
        }
        if (scaleId == SCALE_BOSSA_MIN) {
            return {
                { {0,"m9"}, {0,"m11"}, {5,"m9"}, {5,"m9"}, {2,"m7b5"}, {7,"7b9"}, {0,"m9"}, {7,"13"} },
                { {0,"m9"}, {8,"maj9"}, {2,"m7b5"}, {7,"7b9"}, {5,"m9"}, {10,"13"}, {3,"maj9"}, {1,"13"} }
            };
        }
        if (scaleId == SCALE_CITYPOP) {
            return {
                { {5,"maj9"}, {7,"13"}, {4,"m9"}, {9,"m9"}, {2,"m9"}, {7,"9"}, {0,"maj9"}, {0,"13"} },
                { {5,"maj9"}, {4,"7b9"}, {9,"m9"}, {7,"m9"}, {5,"maj9"}, {5,"m9"}, {4,"m9"}, {9,"13"} }
            };
        }
        if (scaleId == SCALE_KYOTO) {
            return {
                { {5,"maj9"}, {7,"sus2"}, {9,"m11"}, {4,"m9"}, {5,"6/9"}, {0,"maj9"}, {2,"m9"}, {7,"sus2"} },
                { {9,"m11"}, {5,"maj9"}, {0,"6/9"}, {7,"sus2"}, {2,"m9"}, {4,"m7"}, {5,"maj9"}, {7,"9"} }
            };
        }
        if (scaleId == SCALE_MEDIEVAL) {
            return {
                { {0,"m7"}, {10,"sus2"}, {8,"maj7"}, {7,"m7"}, {0,"m9"}, {5,"sus2"}, {10,"6/9"}, {7,"sus2"} },
                { {0,"m9"}, {3,"maj7"}, {10,"sus2"}, {5,"m7"}, {0,"m7"}, {10,"maj7"}, {8,"maj7"}, {7,"m7"} }
            };
        }
        return {};
    }

    static std::vector<std::vector<int>> getDegreeProgressions(int scaleId) {
        switch (scaleId) {
            case SCALE_MINOR:      return { {0,5,2,6,3,5,1,4}, {0,3,5,4,0,2,5,6}, {5,6,0,2,3,6,4,0} };
            case SCALE_MAJOR:      return { {1,4,0,5,3,2,1,4}, {3,2,1,0,5,3,1,4}, {0,5,3,4,1,4,2,5} };
            case SCALE_LYDIAN:     return { {0,1,5,4,0,1,2,4}, {0,4,1,5,0,6,1,0} };
            case SCALE_MIXOLYDIAN: return { {0,6,3,0,1,6,3,4}, {0,3,6,4,0,5,3,6} };
            case SCALE_DORIAN:
            default:               return { {0,3,0,6,3,2,1,6}, {0,5,3,6,0,2,3,4}, {1,4,0,3,5,3,1,6} };
        }
    }

    static ChordBar buildChordFromSpec(int keyPc, int semiOffset, const std::string& rawQ, float spice) {
        std::string q = rawQ;
        if (spice < 30.0f) {
            if (q == "maj9" || q == "6/9") q = "maj7";
            else if (q == "m9" || q == "m11") q = "m7";
            else if (q == "13" || q == "9") q = "7";
        } else if (spice > 80.0f && q == "m9") {
            q = "m11";
        }

        int rootPc = (keyPc + semiOffset) % 12;
        if (rootPc < 0) rootPc += 12;
        auto ivs = getChordIntervals(q);
        std::vector<int> voiced;
        for (int iv : ivs) {
            int m = 48 + rootPc + iv;
            while (m < 54) m += 12;
            while (m > 75) m -= 12;
            voiced.push_back(m);
        }
        std::sort(voiced.begin(), voiced.end());
        voiced.erase(std::unique(voiced.begin(), voiced.end()), voiced.end());

        int bass = 36 + rootPc;
        if (bass < 38) bass += 12;

        ChordBar cb;
        cb.rootPc = rootPc;
        cb.quality = q;
        cb.label = std::string(kNoteNames[rootPc]) + q;
        cb.notes = std::move(voiced);
        cb.bassNote = bass;
        cb.locked = false;
        return cb;
    }

    static ChordBar buildDiatonicChord(int keyPc, int scaleId, int degree, float spice) {
        auto sc = getScaleIntervals(scaleId);
        auto getN = [&](int off) {
            int idx = (degree + off) % 7;
            int oct = (degree + off) / 7;
            return keyPc + sc[idx] + oct * 12;
        };
        int r = getN(0), t = getN(2), f = getN(4), s = getN(6);
        int tInt = (t - r) % 12, fInt = (f - r) % 12, sInt = (s - r) % 12;
        std::string q = "maj7";
        if (tInt == 3 && fInt == 6) q = "m7b5";
        else if (tInt == 3 && sInt == 10) q = (spice > 78.f) ? "m11" : ((spice > 42.f) ? "m9" : "m7");
        else if (tInt == 4 && sInt == 11) q = (spice > 42.f) ? "maj9" : "maj7";
        else if (tInt == 4 && sInt == 10) q = (spice > 58.f) ? "13" : ((spice > 30.f) ? "9" : "7");
        else q = "sus2";
        return buildChordFromSpec(keyPc, sc[degree % 7], q, spice);
    }

    static void voiceLead(std::vector<ChordBar>& chords) {
        for (size_t i = 1; i < chords.size(); ++i) {
            if (chords[i].locked || chords[i].notes.empty() || chords[i - 1].notes.empty()) continue;
            auto avg = [](const std::vector<int>& v) {
                float s = 0.0f; for (int n : v) s += static_cast<float>(n); return s / static_cast<float>(v.size());
            };
            float prevA = avg(chords[i - 1].notes);
            float curA = avg(chords[i].notes);
            if (curA - prevA > 4.5f) {
                for (int& n : chords[i].notes) if (n > 66) n -= 12;
            } else if (prevA - curA > 4.5f) {
                for (int& n : chords[i].notes) if (n < 60) n += 12;
            }
            std::sort(chords[i].notes.begin(), chords[i].notes.end());
            chords[i].notes.erase(std::unique(chords[i].notes.begin(), chords[i].notes.end()), chords[i].notes.end());
        }
    }

    std::vector<ChordBar> generateChords(const PatternConfig& cfg, const FullPattern* existing, bool respectLocks) {
        int nBars = (cfg.bars == 4 || cfg.bars == 8 || cfg.bars == 16) ? cfg.bars : 8;
        std::vector<ChordBar> res;
        res.reserve(static_cast<size_t>(nBars));

        auto specials = getSpecialTemplates(cfg.scale);
        if (!specials.empty()) {
            const auto& tA = specials[randInt(0, static_cast<int>(specials.size()) - 1)];
            const auto& tB = specials[randInt(0, static_cast<int>(specials.size()) - 1)];
            for (int i = 0; i < nBars; ++i) {
                if (respectLocks && existing && i < static_cast<int>(existing->chords.size()) && existing->chords[i].locked) {
                    res.push_back(existing->chords[i]);
                } else {
                    const auto& spec = (i < 8) ? tA[i % tA.size()] : tB[i % tB.size()];
                    res.push_back(buildChordFromSpec(cfg.key, spec.semi, spec.q, cfg.spice));
                }
            }
        } else {
            auto progs = getDegreeProgressions(cfg.scale);
            const auto& pA = progs[randInt(0, static_cast<int>(progs.size()) - 1)];
            const auto& pB = progs[randInt(0, static_cast<int>(progs.size()) - 1)];
            for (int i = 0; i < nBars; ++i) {
                if (respectLocks && existing && i < static_cast<int>(existing->chords.size()) && existing->chords[i].locked) {
                    res.push_back(existing->chords[i]);
                } else {
                    int deg = (i < 8) ? pA[i % pA.size()] : pB[i % pB.size()];
                    res.push_back(buildDiatonicChord(cfg.key, cfg.scale, deg, cfg.spice));
                }
            }
        }

        if (cfg.turnarounds && nBars >= 4 && cfg.scale != SCALE_MEDIEVAL) {
            int last = nBars - 1;
            if (!res[last].locked && randFloat(0.f, 1.f) < 0.72f) {
                int targetPc = res[0].rootPc;
                int domSemi = (randFloat(0.f, 1.f) < 0.5f)
                    ? (targetPc + 7 - cfg.key + 12) % 12
                    : (targetPc + 1 - cfg.key + 12) % 12;
                res[last] = buildChordFromSpec(cfg.key, domSemi, randFloat(0.f, 1.f) < 0.5f ? "13" : "7b9", cfg.spice);
            }
        }

        voiceLead(res);
        return res;
    }

    std::vector<NoteEvent> generateKeysEvents(const PatternConfig& cfg, const std::vector<ChordBar>& chords) {
        struct Hit { int s; float dur; float vel; };
        std::vector<Hit> hits;
        switch (cfg.keysRhythm) {
            case KRHY_BOSSA: hits = { {0, 5.5f, 0.72f}, {6, 5.5f, 0.56f}, {12, 3.5f, 0.52f} }; break;
            case KRHY_SKANK: hits = { {2, 1.1f, 0.68f}, {6, 1.1f, 0.66f}, {10, 1.1f, 0.68f}, {14, 1.1f, 0.64f} }; break;
            case KRHY_LAZY:  hits = { {0, 9.5f, 0.74f}, {10, 5.2f, 0.54f} }; break;
            case KRHY_CHOP:  hits = { {0, 3.0f, 0.76f}, {6, 2.2f, 0.60f}, {10, 3.2f, 0.66f} }; break;
            case KRHY_SUSTAINED:
            default:         hits = { {0, 14.8f, 0.74f} }; break;
        }

        std::vector<NoteEvent> ev;
        for (int bar = 0; bar < static_cast<int>(chords.size()); ++bar) {
            const auto& ch = chords[bar];
            for (const auto& h : hits) {
                for (size_t ni = 0; ni < ch.notes.size(); ++ni) {
                    float v = (ni + 1 == ch.notes.size() ? h.vel * 1.07f : h.vel) * randFloat(0.92f, 1.05f);
                    ev.push_back({ bar, h.s, ch.notes[ni], std::clamp(v, 0.1f, 1.0f), h.dur,
                                   static_cast<float>(ni) * cfg.strumMs + randFloat(-2.0f, 4.0f) });
                }
            }
        }
        return ev;
    }

    std::vector<NoteEvent> generateGuitarEvents(const PatternConfig& cfg, const std::vector<ChordBar>& chords) {
        std::vector<NoteEvent> ev;
        for (int bar = 0; bar < static_cast<int>(chords.size()); ++bar) {
            std::vector<int> gNotes;
            for (int n : chords[bar].notes) {
                int x = n;
                while (x < 52) x += 12;
                while (x > 74) x -= 12;
                gNotes.push_back(x);
            }
            std::sort(gNotes.begin(), gNotes.end());
            if (gNotes.empty()) continue;

            if (cfg.guitarMode == GMODE_BOSSA) {
                std::vector<int> steps = (bar % 2 == 0) ? std::vector<int>{0, 3, 6, 10, 12} : std::vector<int>{2, 4, 8, 11, 14};
                for (size_t idx = 0; idx < steps.size(); ++idx) {
                    int count = std::min(4, static_cast<int>(gNotes.size()));
                    for (int ni = 0; ni < count; ++ni) {
                        float baseV = (idx == 0) ? 0.68f : ((idx % 2 == 1) ? 0.50f : 0.60f);
                        ev.push_back({ bar, steps[idx], gNotes[ni], baseV * randFloat(0.9f, 1.08f),
                                       (idx % 2 == 1) ? 1.4f : 2.6f, static_cast<float>(ni) * randFloat(6.f, 12.f) });
                    }
                }
            } else if (cfg.guitarMode == GMODE_SKANK) {
                for (int st : {2, 6, 10, 14}) {
                    int start = std::max(0, static_cast<int>(gNotes.size()) - 3);
                    for (int ni = start; ni < static_cast<int>(gNotes.size()); ++ni) {
                        ev.push_back({ bar, st, gNotes[ni], 0.68f * randFloat(0.9f, 1.06f), 0.9f,
                                       static_cast<float>(ni - start) * 8.0f });
                    }
                }
            } else if (cfg.guitarMode == GMODE_STRUM) {
                std::vector<int> hits = { 0, 6, 10 };
                for (size_t idx = 0; idx < hits.size(); ++idx) {
                    if (idx == 2 && randFloat(0.f, 1.f) < 0.25f) continue;
                    for (size_t ni = 0; ni < gNotes.size(); ++ni) {
                        ev.push_back({ bar, hits[idx], gNotes[ni], (idx == 0 ? 0.66f : 0.48f) * randFloat(0.88f, 1.06f),
                                       idx == 0 ? 5.2f : 3.2f, static_cast<float>(ni) * randFloat(14.f, 24.f) });
                    }
                }
            } else if (cfg.guitarMode == GMODE_FINGERPICK) {
                std::vector<int> steps = { 0, 3, 6, 8, 10, 12, 14 };
                for (size_t idx = 0; idx < steps.size(); ++idx) {
                    if (idx > 0 && randFloat(0.f, 1.f) < 0.16f) continue;
                    int note = gNotes[idx % gNotes.size()] + ((idx == 4 && randFloat(0.f, 1.f) < 0.4f) ? 12 : 0);
                    ev.push_back({ bar, steps[idx], std::min(79, note),
                                   ((steps[idx] % 4 == 0) ? 0.64f : 0.48f) * randFloat(0.88f, 1.08f), 2.8f, randFloat(-3.f, 7.f) });
                }
            } else if (cfg.guitarMode == GMODE_LICKS) {
                int top = gNotes.back();
                int mid = gNotes[std::max(0, static_cast<int>(gNotes.size()) - 2)];
                ev.push_back({ bar, 2, mid, 0.56f, 3.8f, 0.f });
                ev.push_back({ bar, 2, top, 0.62f, 3.8f, 14.f });
                if (randFloat(0.f, 1.f) < 0.85f) {
                    int ls = 10 + randInt(0, 2);
                    ev.push_back({ bar, ls, top - 2, 0.46f, 0.5f, 0.f });
                    ev.push_back({ bar, ls, top, 0.65f, 3.2f, 34.f });
                }
            } else { // GMODE_RESPONSE
                std::vector<int> steps = { 8, 11, 14 };
                for (size_t idx = 0; idx < steps.size(); ++idx) {
                    ev.push_back({ bar, steps[idx], gNotes[(idx + 1) % gNotes.size()],
                                   0.54f * randFloat(0.88f, 1.06f), 2.5f, static_cast<float>(idx) * 7.0f });
                }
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
            int root = chords[bar].bassNote;
            int fifth = (root + 7 <= 55) ? root + 7 : root - 5;
            int oct = (root + 12 <= 58) ? root + 12 : fifth;
            int nextRoot = chords[(bar + 1) % chords.size()].bassNote;

            if (cfg.bassStyle == BSTYLE_BOSSA) {
                ev.push_back({ bar, 0, root, 0.86f, 5.5f, 0.f });
                ev.push_back({ bar, 6, fifth, 0.62f, 1.8f, 0.f });
                ev.push_back({ bar, 8, fifth, 0.78f, 5.5f, 0.f });
                int app = (bar % 2 == 1 && nextRoot != root) ? (nextRoot > root ? nextRoot - 1 : nextRoot + 1) : root;
                ev.push_back({ bar, 14, app, 0.64f, 1.8f, 0.f });
            } else if (cfg.bassStyle == BSTYLE_HOUSE) {
                std::array<int, 6> steps = { 0, 3, 6, 8, 10, 14 };
                for (size_t i = 0; i < steps.size(); ++i) {
                    int p = (i == 1 || i == 4) ? oct : ((i == 5) ? fifth : root);
                    ev.push_back({ bar, steps[i], p, (steps[i] % 4 == 0) ? 0.86f : 0.72f, 1.7f, 0.f });
                }
            } else if (cfg.bassStyle == BSTYLE_DUB) {
                ev.push_back({ bar, 0, root, 0.84f, 4.5f, 0.f });
                ev.push_back({ bar, 6, fifth, 0.72f, 1.8f, 0.f });
                ev.push_back({ bar, 8, root, 0.88f, 2.6f, 0.f });
                ev.push_back({ bar, 11, fifth, 0.76f, 3.5f, 0.f });
            } else if (cfg.bassStyle == BSTYLE_ROOT) {
                ev.push_back({ bar, 0, root, 0.84f, 14.5f, 0.f });
            } else if (cfg.bassStyle == BSTYLE_ROOT5) {
                ev.push_back({ bar, 0, root, 0.84f, 7.5f, 0.f });
                ev.push_back({ bar, 8, fifth, 0.72f, 5.5f, 0.f });
                if (randFloat(0.f, 1.f) < 0.5f) ev.push_back({ bar, 14, root, 0.62f, 1.8f, 0.f });
            } else if (cfg.bassStyle == BSTYLE_SYNC) {
                std::vector<int> ks;
                for (int s = 0; s < 16; ++s) if (kicks[s] > 0.2f) ks.push_back(s);
                if (ks.empty()) ks = { 0, 10 };
                for (size_t i = 0; i < ks.size(); ++i) {
                    int nextSt = (i + 1 < ks.size()) ? ks[i + 1] : 16;
                    int pitch = root;
                    if (i + 1 == ks.size() && ks[i] >= 12 && randFloat(0.f, 1.f) < 0.5f)
                        pitch = (nextRoot != root) ? (nextRoot > root ? nextRoot - 1 : nextRoot + 1) : fifth;
                    ev.push_back({ bar, ks[i], pitch, ks[i] == 0 ? 0.86f : 0.72f, std::max(1.5f, static_cast<float>(nextSt - ks[i]) - 0.35f), 0.f });
                }
            } else { // BSTYLE_WALKING
                ev.push_back({ bar, 0, root, 0.86f, 3.6f, 0.f });
                ev.push_back({ bar, 4, (root + 4 <= 56) ? root + 4 : fifth, 0.72f, 3.6f, 0.f });
                ev.push_back({ bar, 8, fifth, 0.76f, 3.6f, 0.f });
                int app = (nextRoot > root) ? nextRoot - 1 : nextRoot + 1;
                ev.push_back({ bar, 12, app, 0.70f, 3.5f, 0.f });
            }
        }
        return ev;
    }

    std::array<std::array<float, 16>, kNumDrumLanes> generateDrumGrid(const PatternConfig& cfg) {
        std::array<std::array<float, 16>, kNumDrumLanes> g{};
        const float foley = std::clamp(cfg.foleyDensity / 100.0f, 0.0f, 1.0f);
        // Lanes: 0=Kick, 1=Snare, 2=Rim, 3=CHH, 4=OHH, 5=Shaker, 6=Bongo, 7=Brush, 8=Snap, 9=Wood, 10=Paper, 11=Click
        switch (cfg.drumStyle) {
            case DSTYLE_BOSSA:
                g[0][0] = 0.84f; g[0][6] = 0.56f; g[0][8] = 0.78f; g[0][14] = 0.54f;
                g[2][0] = 0.72f; g[2][3] = 0.78f; g[2][6] = 0.74f; g[2][10] = 0.76f; g[2][12] = 0.70f;
                for (int s = 0; s < 16; ++s) g[5][s] = (s % 4 == 0) ? 0.44f : ((s % 2 == 0) ? 0.28f : 0.18f);
                g[7][4] = 0.36f; g[7][12] = 0.38f;
                g[6][7] = 0.54f; g[6][13] = 0.46f; g[6][15] = 0.58f;
                g[3][0] = 0.36f; g[3][4] = 0.30f; g[3][8] = 0.36f; g[3][12] = 0.30f;
                break;
            case DSTYLE_LOFIHOUSE:
                for (int s : {0, 4, 8, 12}) g[0][s] = 0.94f;
                g[1][4] = 0.80f; g[1][12] = 0.82f;
                g[8][4] = 0.62f; g[8][12] = 0.65f;
                for (int s : {2, 6, 10, 14}) { g[4][s] = 0.58f; g[5][s] = 0.32f; }
                for (int s : {0, 3, 4, 7, 8, 11, 12, 15}) g[3][s] = 0.34f;
                break;
            case DSTYLE_CITYPOP:
                g[0][0] = 0.90f; g[0][6] = 0.68f; g[0][8] = 0.82f; g[0][10] = 0.64f;
                g[1][4] = 0.88f; g[1][12] = 0.90f;
                for (int s = 0; s < 16; s += 2) g[3][s] = (s % 4 == 0) ? 0.72f : 0.48f;
                g[4][14] = 0.48f; g[6][3] = 0.46f; g[6][11] = 0.50f;
                break;
            case DSTYLE_DUB:
                g[0][8] = 0.90f; if (randFloat(0.f, 1.f) < 0.5f) g[0][0] = 0.44f;
                g[2][8] = 0.82f; g[2][3] = 0.46f; g[2][14] = 0.50f;
                for (int s = 0; s < 16; s += 2) g[3][s] = (s % 4 == 2) ? 0.56f : 0.30f;
                for (int s : {2, 6, 10, 14}) g[5][s] = 0.38f;
                g[6][6] = 0.56f; g[6][11] = 0.52f;
                break;
            case DSTYLE_MEDIEVAL:
                g[0][0] = 0.80f; g[0][6] = 0.58f; g[0][8] = 0.72f;
                g[6][4] = 0.68f; g[6][10] = 0.60f; g[6][12] = 0.70f; g[6][15] = 0.48f;
                g[9][2] = 0.50f; g[9][7] = 0.44f; g[9][14] = 0.52f;
                for (int s = 0; s < 16; s += 2) g[5][s] = (s % 4 == 0) ? 0.42f : 0.24f;
                break;
            case DSTYLE_BOOMBAP:
                g[0][0] = 0.95f; g[0][6] = 0.70f; g[0][8] = 0.84f;
                if (randFloat(0.f, 1.f) < 0.5f) g[0][14] = 0.64f;
                g[1][4] = 0.92f; g[1][12] = 0.94f; g[1][7] = 0.24f;
                for (int s = 0; s < 16; s += 2) g[3][s] = (s % 4 == 0) ? 0.76f : 0.44f;
                g[4][14] = 0.50f; g[5][2] = 0.34f; g[5][10] = 0.34f;
                break;
            case DSTYLE_SLEEPY:
                g[0][0] = 0.76f; g[0][10] = 0.68f;
                g[2][4] = 0.68f; g[2][12] = 0.70f;
                g[7][4] = 0.42f; g[7][12] = 0.44f;
                for (int s = 0; s < 16; s += 2) g[5][s] = (s % 4 == 0) ? 0.36f : 0.20f;
                g[3][2] = 0.28f; g[3][10] = 0.28f;
                break;
            case DSTYLE_FOLEY:
                g[0][0] = 0.84f; g[0][9] = 0.68f; g[0][10] = 0.72f;
                g[2][4] = 0.66f; g[8][12] = 0.80f;
                g[1][4] = 0.36f; g[1][12] = 0.44f; g[6][6] = 0.48f;
                for (int s = 0; s < 16; s += 2) g[3][s] = 0.34f;
                break;
            case DSTYLE_HALFTIME:
                g[0][0] = 0.68f; g[7][8] = 0.42f; g[5][4] = 0.26f; g[5][12] = 0.26f;
                break;
            case DSTYLE_DILLA:
            default:
                g[0][0] = 0.92f; if (randFloat(0.f, 1.f) < 0.72f) g[0][7] = 0.68f;
                g[0][10] = 0.86f; if (randFloat(0.f, 1.f) < 0.45f) g[0][11] = 0.54f;
                g[1][4] = 0.84f; g[1][12] = 0.86f;
                if (randFloat(0.f, 1.f) < 0.65f) g[1][15] = 0.26f;
                if (randFloat(0.f, 1.f) < 0.5f) g[2][9] = 0.38f;
                for (int s = 0; s < 16; s += 2) g[3][s] = (s % 4 == 0) ? 0.68f : 0.40f;
                if (randFloat(0.f, 1.f) < 0.5f) g[4][14] = 0.46f;
                break;
        }

        if (foley > 0.12f && cfg.drumStyle != DSTYLE_HALFTIME) {
            if (randFloat(0.f, 1.f) < foley * 0.8f) {
                int st = (cfg.drumStyle == DSTYLE_BOSSA) ? 12 : 4;
                g[8][st] = std::max(g[8][st], 0.44f * foley);
            }
            if (randFloat(0.f, 1.f) < foley * 0.8f) {
                static const int ws[3] = { 3, 5, 11 };
                int st = ws[randInt(0, 2)];
                g[9][st] = std::max(g[9][st], 0.50f * foley);
            }
            if (randFloat(0.f, 1.f) < foley * 0.75f) {
                static const int ps[4] = { 2, 6, 10, 14 };
                g[10][ps[randInt(0, 3)]] = 0.46f * foley;
            }
            if (randFloat(0.f, 1.f) < foley * 0.65f) {
                static const int cs[3] = { 0, 8, 15 };
                g[11][cs[randInt(0, 2)]] = 0.42f * foley;
            }
        }
        return g;
    }
};

} // namespace tapechord
