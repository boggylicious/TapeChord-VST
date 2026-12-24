#pragma once

#include <array>
#include <string>
#include <vector>

namespace tapechord {

static constexpr int kNumKits = 19;
static constexpr int kNumScales = 10;
static constexpr int kNumKeysPresets = 14;
static constexpr int kNumGuitarPresets = 7;
static constexpr int kNumBassPresets = 6;
static constexpr int kNumDrumStyles = 10;
static constexpr int kNumDrumLanes = 12;
static constexpr int kNumAtmosTypes = 10; // 9 real CC0 field recordings + Off

inline const std::array<const char*, 12> kNoteNames = {
    "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"
};

enum ScaleId : int {
    SCALE_BOSSA_MAJ = 0,
    SCALE_BOSSA_MIN,
    SCALE_CITYPOP,
    SCALE_KYOTO,
    SCALE_MEDIEVAL,
    SCALE_DORIAN,
    SCALE_MINOR,
    SCALE_MAJOR,
    SCALE_LYDIAN,
    SCALE_MIXOLYDIAN
};

inline const std::array<const char*, kNumScales> kScaleNames = {
    "Bossa Major (Jobim)",
    "Bossa Minor (Blue Bossa)",
    "City Pop (Royal Road)",
    "Kyoto / Asian Pentatonic",
    "Medieval Modal (Tavern)",
    "Dorian (Lo-Fi)",
    "Natural Minor",
    "Major (Chillhop)",
    "Lydian (Dreamy)",
    "Mixolydian"
};

inline const std::array<const char*, kNumKeysPresets> kKeysPresetNames = {
    "1977 Rhodes Stage 73 (Real)",
    "DX7 City Pop FM EP",
    "Midnight Wurli EP",
    "Sleepy Felt Piano (Steinway)",
    "Cassette Rhodes Keys",
    "Dusty House / Dub Organ",
    "Mello Tape Pad",
    "Rainy Cloud Strings",
    "Warm Juno Polysynth",
    "Kyoto Koto / Harp Pluck",
    "Medieval Folk Harp (Real)",
    "Kenyan Kalimba (Real)",
    "Cozy Felt Kalimba",
    "Nostalgic Music Box"
};

inline const std::array<const char*, kNumGuitarPresets> kGuitarPresetNames = {
    "Bossa Nylon Classical",
    "Clean Jazz Hollowbody",
    "Muted Neo-Soul Strat",
    "Warm Bedroom Acoustic",
    "Dreamy Tape Chorus Gtr",
    "Vintage Tremolo Guitar",
    "Plucky Jazz Mute"
};

inline const std::array<const char*, kNumBassPresets> kBassPresetNames = {
    "Bossa Acoustic Bass (Real)",
    "Flatwound P-Bass",
    "Warm Sub Sine / Dub",
    "Upright Contrabass (Real)",
    "Analog Moog/Juno Bass",
    "Muted Pick / City Pop Bass"
};

enum KeysRhythmId : int { KRHY_BOSSA = 0, KRHY_SUSTAINED, KRHY_LAZY, KRHY_CHOP, KRHY_SKANK };
inline const std::array<const char*, 5> kKeysRhythmNames = {
    "Bossa Syncopated", "Lush Sustained", "Lazy Off-Beat", "Boom-Bap / House Stabs", "Dub Reggae Skank"
};

enum GuitarModeId : int { GMODE_BOSSA = 0, GMODE_FINGERPICK, GMODE_LICKS, GMODE_STRUM, GMODE_SKANK, GMODE_RESPONSE };
inline const std::array<const char*, 6> kGuitarModeNames = {
    "Bossa Nova Clave Comp", "Fingerpick Arpeggio", "Neo-Soul Plucks & Licks",
    "Jazz / Indie Chord Strum", "Reggae Dub Skank", "Call & Response"
};

enum BassStyleId : int { BSTYLE_BOSSA = 0, BSTYLE_SYNC, BSTYLE_WALKING, BSTYLE_HOUSE, BSTYLE_DUB, BSTYLE_ROOT5, BSTYLE_ROOT };
inline const std::array<const char*, 7> kBassStyleNames = {
    "Bossa Nova Clave Bass", "Sync to Kick", "Jazzy Walking",
    "House / City Pop Octave", "Dub Sub Bounce", "Root + 5th", "Warm Sustained Root"
};

enum DrumStyleId : int {
    DSTYLE_BOSSA = 0, DSTYLE_DILLA, DSTYLE_BOOMBAP, DSTYLE_LOFIHOUSE,
    DSTYLE_CITYPOP, DSTYLE_DUB, DSTYLE_MEDIEVAL, DSTYLE_SLEEPY, DSTYLE_FOLEY, DSTYLE_HALFTIME
};
inline const std::array<const char*, kNumDrumStyles> kDrumStyleNames = {
    "Bossa Nova Lo-Fi", "J Dilla Swing", "Dusty Boom-Bap", "Lo-Fi House (4/4)",
    "City Pop Groove", "Dub / Reggae One-Drop", "Medieval Tavern Perc",
    "Sleepy Study", "Cozy Bedroom Foley", "Ambient / Deep Sleep"
};

// 9 REAL CC0 STEREO FIELD RECORDINGS + Off
enum AtmosId : int {
    ATMOS_OCEAN = 0, ATMOS_RAIN, ATMOS_VINYL, ATMOS_RIVER, ATMOS_CAFE,
    ATMOS_FIRE, ATMOS_NIGHT, ATMOS_WIND, ATMOS_FOREST, ATMOS_OFF
};
inline const std::array<const char*, kNumAtmosTypes> kAtmosNames = {
    "Ocean Coast Waves (Real)",
    "Soft Rural Rain (Real)",
    "Vinyl Crackle & Hiss (Real)",
    "Mountain River Stream (Real)",
    "Cozy Coffee Shop (Real)",
    "Fireplace Campfire (Real)",
    "Night Crickets (Real)",
    "Gentle Breeze Wind (Real)",
    "Forest Birds (Real)",
    "Off"
};

struct DrumLaneInfo {
    const char* name;
    int gmMidiNote;
    bool isFoley;
};

inline const std::array<DrumLaneInfo, kNumDrumLanes> kDrumLanes = {{
    { "Kick",    36, false },
    { "Snare",   38, false },
    { "Rim/Clv", 37, false },
    { "Cl Hat",  42, false },
    { "Op Hat",  46, false },
    { "Shaker",  70, false },
    { "Bongo",   63, false },
    { "Brush",   82, false },
    { "Snap",    39, true  },
    { "Wood",    56, true  },
    { "Paper",   69, true  },
    { "TapeCk",  49, true  }
}};

struct BeatKitPreset {
    const char* id;
    const char* name;
    int key;
    int scale;
    float bpm;
    float swing;
    float foley;
    int keysRhythm;
    int keysPreset;
    int guitarPreset;
    int guitarMode;
    int bassPreset;
    int bassStyle;
    int drumStyle;
    int atmosA;
    int atmosB;
    float wow, drive, lpFilter, hpFilter, crush, chorus, trem, space, delay, duck;
};

// Calibrated for CLEAN, WARM, ZERO-DISTORTION studio sound out of the box!
inline const std::array<BeatKitPreset, kNumKits> kBeatKits = {{
    { "bossa",     "Bossa Nova Lo-Fi (Rio)",       5, SCALE_BOSSA_MAJ,  84.f, 53.f, 48.f, KRHY_BOSSA,     0, 0, GMODE_BOSSA,      0, BSTYLE_BOSSA,   DSTYLE_BOSSA,     ATMOS_OCEAN,  ATMOS_VINYL, 0.18f, 0.08f, 0.78f, 0.03f, 0.00f, 0.24f, 0.16f, 0.36f, 0.18f, 0.16f },
    { "kyoto",     "Asian / Kyoto Koto Lo-Fi",     2, SCALE_KYOTO,      78.f, 58.f, 55.f, KRHY_SUSTAINED, 9, 3, GMODE_FINGERPICK, 3, BSTYLE_ROOT5,   DSTYLE_DILLA,     ATMOS_RIVER,  ATMOS_FOREST,0.20f, 0.06f, 0.76f, 0.03f, 0.00f, 0.22f, 0.10f, 0.46f, 0.28f, 0.22f },
    { "citypop",   "Japanese Neo City Pop",        3, SCALE_CITYPOP,    98.f, 54.f, 28.f, KRHY_LAZY,      1, 2, GMODE_STRUM,      5, BSTYLE_HOUSE,   DSTYLE_CITYPOP,   ATMOS_VINYL,  ATMOS_WIND,  0.14f, 0.10f, 0.86f, 0.03f, 0.00f, 0.42f, 0.18f, 0.34f, 0.20f, 0.26f },
    { "lofihouse", "Lo-Fi House (4-on-the-Floor)", 9, SCALE_DORIAN,    120.f, 55.f, 25.f, KRHY_CHOP,      5, 6, GMODE_RESPONSE,   4, BSTYLE_HOUSE,   DSTYLE_LOFIHOUSE, ATMOS_VINYL,  ATMOS_OFF,   0.22f, 0.22f, 0.70f, 0.04f, 0.12f, 0.34f, 0.10f, 0.38f, 0.24f, 0.56f },
    { "dub",       "Lo-Fi Reggae / Dub Chill",     7, SCALE_MINOR,      76.f, 56.f, 42.f, KRHY_SKANK,     5, 2, GMODE_SKANK,      2, BSTYLE_DUB,     DSTYLE_DUB,       ATMOS_OCEAN,  ATMOS_VINYL, 0.18f, 0.12f, 0.74f, 0.03f, 0.00f, 0.22f, 0.18f, 0.50f, 0.56f, 0.20f },
    { "medieval",  "Medieval Tavern Fantasy",      2, SCALE_MEDIEVAL,   76.f, 54.f, 65.f, KRHY_SUSTAINED,10, 0, GMODE_FINGERPICK, 3, BSTYLE_ROOT5,   DSTYLE_MEDIEVAL,  ATMOS_FIRE,   ATMOS_FOREST,0.16f, 0.06f, 0.74f, 0.03f, 0.00f, 0.18f, 0.06f, 0.48f, 0.22f, 0.12f },
    { "rnb",       "Lo-Fi R&B / Late Night Soul",  8, SCALE_MINOR,      72.f, 60.f, 40.f, KRHY_SUSTAINED, 0, 1, GMODE_LICKS,      2, BSTYLE_SYNC,    DSTYLE_DILLA,     ATMOS_RAIN,   ATMOS_VINYL, 0.20f, 0.10f, 0.74f, 0.03f, 0.00f, 0.34f, 0.22f, 0.42f, 0.22f, 0.32f },
    { "indie",     "Lo-Fi Indie / Bedroom Pop",    4, SCALE_MAJOR,      90.f, 54.f, 35.f, KRHY_SUSTAINED, 8, 4, GMODE_STRUM,      1, BSTYLE_ROOT5,   DSTYLE_BOOMBAP,   ATMOS_WIND,   ATMOS_FOREST,0.34f, 0.12f, 0.76f, 0.04f, 0.00f, 0.48f, 0.24f, 0.42f, 0.26f, 0.20f },
    { "sadguitar", "Sad Acoustic / Emo Lo-Fi",     9, SCALE_MINOR,      70.f, 57.f, 50.f, KRHY_SUSTAINED, 3, 3, GMODE_FINGERPICK, 1, BSTYLE_ROOT,    DSTYLE_SLEEPY,    ATMOS_RAIN,   ATMOS_VINYL, 0.24f, 0.06f, 0.68f, 0.04f, 0.00f, 0.28f, 0.10f, 0.50f, 0.24f, 0.20f },
    { "chillwave", "Chillwave / Synthwave Lo-Fi",  5, SCALE_LYDIAN,     92.f, 52.f, 20.f, KRHY_SUSTAINED, 8, 5, GMODE_RESPONSE,   4, BSTYLE_HOUSE,   DSTYLE_CITYPOP,   ATMOS_OCEAN,  ATMOS_WIND,  0.36f, 0.14f, 0.72f, 0.05f, 0.06f, 0.52f, 0.24f, 0.50f, 0.36f, 0.36f },
    { "deepsleep", "Deep Sleep / Meditation",      0, SCALE_LYDIAN,     60.f, 50.f, 15.f, KRHY_SUSTAINED, 7, 0, GMODE_RESPONSE,   2, BSTYLE_ROOT,    DSTYLE_HALFTIME,  ATMOS_RIVER,  ATMOS_NIGHT, 0.24f, 0.04f, 0.60f, 0.02f, 0.00f, 0.40f, 0.08f, 0.62f, 0.34f, 0.08f },
    { "rainy",     "Rainy Tokyo Cafe",             2, SCALE_DORIAN,     78.f, 60.f, 50.f, KRHY_SUSTAINED, 0, 1, GMODE_FINGERPICK, 1, BSTYLE_SYNC,    DSTYLE_DILLA,     ATMOS_RAIN,   ATMOS_CAFE,  0.22f, 0.10f, 0.72f, 0.03f, 0.00f, 0.28f, 0.20f, 0.40f, 0.22f, 0.30f },
    { "jazzy",     "Jazzy Midnight NYC",           5, SCALE_BOSSA_MIN,  86.f, 62.f, 38.f, KRHY_LAZY,      3, 1, GMODE_LICKS,      3, BSTYLE_WALKING, DSTYLE_DILLA,     ATMOS_CAFE,   ATMOS_VINYL, 0.16f, 0.08f, 0.78f, 0.03f, 0.00f, 0.18f, 0.08f, 0.34f, 0.16f, 0.20f },
    { "sleepy",    "Sleepy 3AM Study",             9, SCALE_MINOR,      68.f, 56.f, 45.f, KRHY_SUSTAINED, 6, 3, GMODE_RESPONSE,   2, BSTYLE_ROOT,    DSTYLE_SLEEPY,    ATMOS_NIGHT,  ATMOS_RAIN,  0.28f, 0.06f, 0.64f, 0.04f, 0.00f, 0.38f, 0.12f, 0.50f, 0.28f, 0.24f },
    { "neosoul",   "Neo-Soul Sunset",              7, SCALE_DORIAN,     88.f, 61.f, 36.f, KRHY_LAZY,      2, 2, GMODE_STRUM,      1, BSTYLE_SYNC,    DSTYLE_BOOMBAP,   ATMOS_VINYL,  ATMOS_WIND,  0.16f, 0.12f, 0.80f, 0.03f, 0.00f, 0.30f, 0.24f, 0.30f, 0.18f, 0.32f },
    { "bedroom",   "Cozy Bedroom Foley",           0, SCALE_LYDIAN,     74.f, 58.f, 75.f, KRHY_SUSTAINED,11, 4, GMODE_FINGERPICK, 4, BSTYLE_ROOT5,   DSTYLE_FOLEY,     ATMOS_FIRE,   ATMOS_RAIN,  0.24f, 0.08f, 0.70f, 0.04f, 0.00f, 0.32f, 0.14f, 0.44f, 0.30f, 0.22f },
    { "vhs",       "90s VHS Anime Chill",          3, SCALE_MAJOR,      82.f, 57.f, 30.f, KRHY_SUSTAINED, 8, 5, GMODE_RESPONSE,   4, BSTYLE_ROOT5,   DSTYLE_DILLA,     ATMOS_VINYL,  ATMOS_WIND,  0.40f, 0.18f, 0.66f, 0.06f, 0.12f, 0.48f, 0.26f, 0.44f, 0.30f, 0.36f },
    { "ambient",   "Ambient Lo-Fi Cloud",          2, SCALE_LYDIAN,     64.f, 52.f, 28.f, KRHY_SUSTAINED, 7, 4, GMODE_FINGERPICK, 2, BSTYLE_ROOT,    DSTYLE_HALFTIME,  ATMOS_FOREST, ATMOS_RIVER, 0.24f, 0.04f, 0.68f, 0.03f, 0.00f, 0.44f, 0.10f, 0.62f, 0.38f, 0.14f },
    { "sp404",     "Dusty SP-404 Boom-Bap",        0, SCALE_MINOR,      86.f, 63.f, 45.f, KRHY_CHOP,      4, 6, GMODE_LICKS,      5, BSTYLE_SYNC,    DSTYLE_BOOMBAP,   ATMOS_VINYL,  ATMOS_CAFE,  0.28f, 0.24f, 0.66f, 0.05f, 0.18f, 0.22f, 0.10f, 0.28f, 0.18f, 0.48f }
}};

} // namespace tapechord
