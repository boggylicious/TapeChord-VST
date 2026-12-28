#pragma once

#include <array>
#include <string>
#include <vector>

namespace tapechord {

static constexpr int kNumExpansionPacks = 7;
static constexpr int kNumKits = 35; // 7 Genre Expansion Packs x 5 Signature Kits each!
static constexpr int kNumScales = 14;
static constexpr int kNumKeysPresets = 18;
static constexpr int kNumGuitarPresets = 8;
static constexpr int kNumBassPresets = 10;
static constexpr int kNumKeysRhythms = 8;
static constexpr int kNumGuitarModes = 7;
static constexpr int kNumBassStyles = 10;
static constexpr int kNumDrumStyles = 16;
static constexpr int kNumDrumKits = 8; // bossa, lofi, rusty, studio, house909, synth80s, dnb_ukg, trap808
static constexpr int kNumDrumLanes = 12;
static constexpr int kNumAtmosTypes = 10;

enum ExpansionPackId : int {
    PACK_LOFI_BOSSA = 0,
    PACK_AFRO_HOUSE,
    PACK_NEOSOUL_RNB,
    PACK_UKG_DNB,
    PACK_SYNTHWAVE_FUNK,
    PACK_CINEMATIC,
    PACK_TRAP_HIPHOP
};

inline const std::array<const char*, kNumExpansionPacks> kExpansionPackNames = {
    "Lo-Fi & Bossa",
    "Afro & Deep House",
    "Neo-Soul & R&B",
    "UKG & Liquid DnB",
    "Synthwave & Funk",
    "Cinematic & Film",
    "Trap & Hip-Hop"
};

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
    SCALE_MIXOLYDIAN,
    SCALE_AFRO_HOUSE,
    SCALE_NEOSOUL_GOSPEL,
    SCALE_SYNTHWAVE_80S,
    SCALE_DARK_TRAP
};

inline const std::array<const char*, kNumScales> kScaleNames = {
    "Bossa Major (Jobim)",
    "Bossa Minor (Blue Bossa)",
    "City Pop (Royal Road)",
    "Kyoto / Asian Pentatonic",
    "Medieval Modal (Tavern)",
    "Dorian (Lo-Fi / House)",
    "Natural Minor",
    "Major (Chillhop)",
    "Lydian (Cinematic Dream)",
    "Mixolydian (Funk / Dub)",
    "Afro / Organic Minor",
    "Neo-Soul / Gospel",
    "Synthwave 80s Nostalgia",
    "Dark Melodic Trap"
};

inline const std::array<const char*, kNumKeysPresets> kKeysPresetNames = {
    "1977 Rhodes Stage 73",     // 0  -> rhodes
    "DX7 City Pop FM EP",       // 1  -> rhodes + FM bell
    "Wurlitzer EP200",          // 2  -> wurli
    "Una Corda Felt Piano",     // 3  -> piano
    "Hohner Pianet T",          // 4  -> pianet
    "Gospel / Dub Organ",       // 5  -> organ (or additive)
    "Mello Tape Pad",           // 6  -> piano/synth velvet swell
    "Studio Cello & Strings",   // 7  -> strings (real!)
    "Warm Juno Polysynth",      // 8  -> synth (real analog!)
    "Kyoto Koto / Lyre Pluck",  // 9  -> lyre
    "Medieval Folk Harp",       // 10 -> harp
    "Kenyan Kalimba",           // 11 -> kalimba
    "Cozy Felt Kalimba",        // 12 -> kalimba warm
    "Nostalgic Music Box",      // 13 -> kalimba high chime
    "Yamaha CP80 Electric Grand",// 14 -> cp80 (real!)
    "80s Analog Brass Pad",     // 15 -> synth + PolyBLEP brass
    "Liquid Atmospheric Pad",   // 16 -> strings + airy shimmer
    "Dark Trap Bell Piano"      // 17 -> piano + dark bell transient
};

inline const std::array<const char*, kNumGuitarPresets> kGuitarPresetNames = {
    "Bossa Warm Acoustic",      // 0 -> acoustic
    "Clean Jazz Hollowbody",    // 1 -> electric (warm jazz amp)
    "Muted Neo-Soul Strat",     // 2 -> funk/electric
    "Intimate Bedroom Acoustic",// 3 -> acoustic
    "Dreamy Tape Chorus Gtr",   // 4 -> electric
    "Vintage Tremolo Guitar",   // 5 -> electric
    "Plucky Jazz Mute",         // 6 -> electric
    "Nu-Disco Funk Chank"       // 7 -> funk (crisp studio funk!)
};

inline const std::array<const char*, kNumBassPresets> kBassPresetNames = {
    "Bossa Acoustic Upright",   // 0 -> upright
    "Flatwound P-Bass",         // 1 -> electric
    "Warm Sub Sine / Dub",      // 2 -> pure sub
    "Late-Night Sneaky Upright",// 3 -> upright
    "Analog Moog / Juno Bass",  // 4 -> meatbass / PolyBLEP
    "City Pop Electric Bass",   // 5 -> electric
    "Nu-Disco Slap Funk Bass",  // 6 -> slap (real!)
    "Deep 808 Sub Glide",       // 7 -> sub808 (real!)
    "Liquid DnB Reese Bass",    // 8 -> detuned stereo Reese + meatbass
    "Afro House FM Log-Drum"    // 9 -> punchy FM log-drum + sub
};

enum KeysRhythmId : int {
    KRHY_BOSSA = 0,
    KRHY_SUSTAINED,
    KRHY_LAZY,
    KRHY_CHOP,
    KRHY_SKANK,
    KRHY_HOUSE_STABS,
    KRHY_SYNTH_ARP,
    KRHY_LIQUID_FLOAT
};
inline const std::array<const char*, kNumKeysRhythms> kKeysRhythmNames = {
    "Bossa Syncopated",
    "Lush Sustained",
    "Lazy Off-Beat",
    "Boom-Bap / Soul Chops",
    "Dub Reggae Skank",
    "Afro / Deep House Stabs",
    "80s Synthwave 8th Arp",
    "UKG / Liquid DnB Float"
};

enum GuitarModeId : int {
    GMODE_BOSSA = 0,
    GMODE_FINGERPICK,
    GMODE_LICKS,
    GMODE_STRUM,
    GMODE_SKANK,
    GMODE_RESPONSE,
    GMODE_FUNK_CHANK
};
inline const std::array<const char*, kNumGuitarModes> kGuitarModeNames = {
    "Bossa Nova Clave Comp",
    "Fingerpick Arpeggio",
    "Neo-Soul Plucks & Licks",
    "Jazz / Indie Chord Strum",
    "Reggae Dub Skank",
    "Call & Response",
    "Nu-Disco / Funk 16th Chank"
};

enum BassStyleId : int {
    BSTYLE_BOSSA = 0,
    BSTYLE_SYNC,
    BSTYLE_WALKING,
    BSTYLE_HOUSE,
    BSTYLE_DUB,
    BSTYLE_ROOT5,
    BSTYLE_ROOT,
    BSTYLE_AFRO_LOG,
    BSTYLE_SYNTH_8THS,
    BSTYLE_TRAP_808
};
inline const std::array<const char*, kNumBassStyles> kBassStyleNames = {
    "Bossa Nova Clave Bass",
    "Sync to Kick",
    "Jazzy Walking",
    "House / Disco Octave",
    "Dub Sub Bounce",
    "Root + 5th",
    "Warm Sustained Root",
    "Afro House Log-Drum",
    "Synthwave Driving 8ths",
    "Trap 808 / DnB Reese"
};

enum DrumStyleId : int {
    DSTYLE_BOSSA = 0,
    DSTYLE_DILLA,
    DSTYLE_BOOMBAP,
    DSTYLE_LOFIHOUSE,
    DSTYLE_CITYPOP,
    DSTYLE_DUB,
    DSTYLE_MEDIEVAL,
    DSTYLE_SLEEPY,
    DSTYLE_FOLEY,
    DSTYLE_HALFTIME,
    DSTYLE_AFRO_HOUSE,
    DSTYLE_NEOSOUL_POCKET,
    DSTYLE_UKG_2STEP,
    DSTYLE_LIQUID_DNB,
    DSTYLE_SYNTHWAVE_80S,
    DSTYLE_MELODIC_TRAP
};
inline const std::array<const char*, kNumDrumStyles> kDrumStyleNames = {
    "Bossa Nova Lo-Fi",
    "J Dilla Swing",
    "Dusty Boom-Bap",
    "Deep / Lo-Fi House (4/4)",
    "City Pop Groove",
    "Dub / Reggae One-Drop",
    "Medieval Tavern Perc",
    "Sleepy Study",
    "Cozy Bedroom Foley",
    "Cinematic / Ambient",
    "Afro / Organic House",
    "Neo-Soul Drunk Pocket",
    "UK Garage 2-Step",
    "Liquid DnB Rolling Break",
    "80s Synthwave / Nu-Disco",
    "Melodic Trap (Hi-Hat Rolls)"
};

// 9 Stereo Field Recordings + Off
enum AtmosId : int {
    ATMOS_OCEAN = 0, ATMOS_RAIN, ATMOS_VINYL, ATMOS_RIVER, ATMOS_CAFE,
    ATMOS_FIRE, ATMOS_NIGHT, ATMOS_WIND, ATMOS_FOREST, ATMOS_OFF
};
inline const std::array<const char*, kNumAtmosTypes> kAtmosNames = {
    "Ocean Coast Waves",
    "Soft Rural Rain",
    "Vinyl Crackle & Hiss",
    "Mountain River Stream",
    "Cozy Coffee Shop",
    "Fireplace Campfire",
    "Night Crickets",
    "Gentle Breeze Wind",
    "Forest Birds",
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
    { "Perc/Cg", 63, false },
    { "Ride/Br", 82, false },
    { "Clap/Sn", 39, true  },
    { "Wood/Cb", 56, true  },
    { "Foley 1", 69, true  },
    { "Foley 2", 49, true  }
}};

struct BeatKitPreset {
    int pack;
    const char* id;
    const char* shortName;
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

// 35 Studio-Calibrated Beat Kits across 7 Expansion Packs (Clean Headroom, Zero Distortion!)
inline const std::array<BeatKitPreset, kNumKits> kBeatKits = {{
    // ==================== PACK 0: LO-FI & BOSSA NOVA (5 Kits) ====================
    { PACK_LOFI_BOSSA, "bossa",      "Bossa Rio",     "[Lo-Fi] Bossa Nova (Rio)",        5, SCALE_BOSSA_MAJ,      84.f, 53.f, 45.f, KRHY_BOSSA,       0, 0, GMODE_BOSSA,      0, BSTYLE_BOSSA,     DSTYLE_BOSSA,          ATMOS_OCEAN,  ATMOS_VINYL, 0.16f, 0.08f, 0.80f, 0.03f, 0.00f, 0.22f, 0.16f, 0.36f, 0.18f, 0.14f },
    { PACK_LOFI_BOSSA, "kyoto",      "Kyoto Koto",    "[Lo-Fi] Kyoto Koto Garden",       2, SCALE_KYOTO,          78.f, 58.f, 52.f, KRHY_SUSTAINED,   9, 3, GMODE_FINGERPICK, 3, BSTYLE_ROOT5,     DSTYLE_DILLA,          ATMOS_RIVER,  ATMOS_FOREST,0.18f, 0.06f, 0.78f, 0.03f, 0.00f, 0.22f, 0.10f, 0.46f, 0.26f, 0.20f },
    { PACK_LOFI_BOSSA, "tokyocafe",  "Tokyo Cafe",    "[Lo-Fi] Rainy Tokyo Cafe",        0, SCALE_BOSSA_MIN,      78.f, 58.f, 42.f, KRHY_LAZY,        3, 1, GMODE_FINGERPICK, 3, BSTYLE_WALKING,   DSTYLE_SLEEPY,         ATMOS_RAIN,   ATMOS_CAFE,  0.22f, 0.08f, 0.72f, 0.04f, 0.00f, 0.24f, 0.10f, 0.44f, 0.20f, 0.22f },
    { PACK_LOFI_BOSSA, "midnight",   "Midnight NYC",  "[Lo-Fi] Jazzy Midnight NYC",     10, SCALE_DORIAN,         82.f, 61.f, 38.f, KRHY_LAZY,        0, 1, GMODE_LICKS,      3, BSTYLE_WALKING,   DSTYLE_DILLA,          ATMOS_VINYL,  ATMOS_RAIN,  0.20f, 0.10f, 0.74f, 0.04f, 0.00f, 0.26f, 0.20f, 0.42f, 0.22f, 0.28f },
    { PACK_LOFI_BOSSA, "sp404",      "Dusty SP-404",  "[Lo-Fi] Dusty SP-404 Study",      3, SCALE_DORIAN,         86.f, 60.f, 48.f, KRHY_CHOP,        4, 6, GMODE_RESPONSE,   1, BSTYLE_SYNC,      DSTYLE_BOOMBAP,        ATMOS_VINYL,  ATMOS_OFF,   0.26f, 0.18f, 0.66f, 0.05f, 0.16f, 0.18f, 0.10f, 0.32f, 0.18f, 0.36f },

    // ==================== PACK 1: AFRO & ORGANIC / DEEP HOUSE (5 Kits) ====================
    { PACK_AFRO_HOUSE, "tulum",      "Tulum Organic", "[House] Tulum Organic Sunset",    9, SCALE_AFRO_HOUSE,    120.f, 54.f, 38.f, KRHY_HOUSE_STABS, 0, 0, GMODE_FINGERPICK, 9, BSTYLE_AFRO_LOG,  DSTYLE_AFRO_HOUSE,     ATMOS_OCEAN,  ATMOS_FOREST,0.08f, 0.10f, 0.86f, 0.03f, 0.00f, 0.26f, 0.12f, 0.44f, 0.34f, 0.46f },
    { PACK_AFRO_HOUSE, "lagosafro",  "Afro Log-Drum", "[House] Lagos Afro Log-Drum",     2, SCALE_AFRO_HOUSE,    118.f, 56.f, 44.f, KRHY_HOUSE_STABS, 2, 2, GMODE_RESPONSE,   9, BSTYLE_AFRO_LOG,  DSTYLE_AFRO_HOUSE,     ATMOS_NIGHT,  ATMOS_OFF,   0.06f, 0.12f, 0.88f, 0.03f, 0.00f, 0.20f, 0.10f, 0.36f, 0.30f, 0.50f },
    { PACK_AFRO_HOUSE, "berlindeep", "Berlin Deep",   "[House] Berlin Deep House",       5, SCALE_DORIAN,        122.f, 54.f, 22.f, KRHY_HOUSE_STABS, 5, 6, GMODE_RESPONSE,   4, BSTYLE_HOUSE,     DSTYLE_LOFIHOUSE,      ATMOS_VINYL,  ATMOS_OFF,   0.14f, 0.18f, 0.74f, 0.04f, 0.06f, 0.30f, 0.08f, 0.42f, 0.32f, 0.58f },
    { PACK_AFRO_HOUSE, "ibiza",      "Ibiza Rhodes",  "[House] Ibiza Balearic Rhodes",   7, SCALE_MAJOR,         121.f, 53.f, 30.f, KRHY_HOUSE_STABS, 0, 1, GMODE_STRUM,      5, BSTYLE_HOUSE,     DSTYLE_LOFIHOUSE,      ATMOS_OCEAN,  ATMOS_WIND,  0.10f, 0.10f, 0.88f, 0.03f, 0.00f, 0.34f, 0.18f, 0.46f, 0.30f, 0.48f },
    { PACK_AFRO_HOUSE, "melodichse", "Melodic Deep",  "[House] Anjuna Melodic Deep",     4, SCALE_MINOR,         124.f, 52.f, 18.f, KRHY_SYNTH_ARP,   8, 4, GMODE_FINGERPICK, 4, BSTYLE_SYNTH_8THS,DSTYLE_LOFIHOUSE,      ATMOS_WIND,   ATMOS_OFF,   0.06f, 0.12f, 0.86f, 0.03f, 0.00f, 0.38f, 0.10f, 0.52f, 0.38f, 0.54f },

    // ==================== PACK 2: NEO-SOUL / R&B / GOSPEL (5 Kits) ====================
    { PACK_NEOSOUL_RNB,"erykah",     "Erykah Pocket", "[Soul] Erykah Pocket Rhodes",     8, SCALE_NEOSOUL_GOSPEL, 74.f, 62.f, 40.f, KRHY_LAZY,        0, 2, GMODE_LICKS,      1, BSTYLE_SYNC,      DSTYLE_NEOSOUL_POCKET, ATMOS_VINYL,  ATMOS_OFF,   0.16f, 0.10f, 0.80f, 0.03f, 0.00f, 0.30f, 0.24f, 0.36f, 0.18f, 0.26f },
    { PACK_NEOSOUL_RNB,"glasper",    "Gospel Organ",  "[Soul] Glasper Gospel Keys",      1, SCALE_NEOSOUL_GOSPEL, 78.f, 60.f, 32.f, KRHY_SUSTAINED,   5, 1, GMODE_LICKS,      1, BSTYLE_WALKING,   DSTYLE_NEOSOUL_POCKET, ATMOS_VINYL,  ATMOS_CAFE,  0.12f, 0.12f, 0.82f, 0.03f, 0.00f, 0.32f, 0.18f, 0.44f, 0.20f, 0.22f },
    { PACK_NEOSOUL_RNB,"silkrnb",    "Late Night R&B","[Soul] Late Night Silk R&B",      6, SCALE_MINOR,          70.f, 59.f, 35.f, KRHY_SUSTAINED,   2, 1, GMODE_LICKS,      2, BSTYLE_SYNC,      DSTYLE_NEOSOUL_POCKET, ATMOS_RAIN,   ATMOS_VINYL, 0.16f, 0.08f, 0.78f, 0.03f, 0.00f, 0.34f, 0.20f, 0.44f, 0.24f, 0.30f },
    { PACK_NEOSOUL_RNB,"tommisch",   "Misch Groove",  "[Soul] Tom Misch Guitar Soul",    9, SCALE_DORIAN,         92.f, 58.f, 36.f, KRHY_CHOP,        0, 2, GMODE_FUNK_CHANK, 6, BSTYLE_SYNC,      DSTYLE_NEOSOUL_POCKET, ATMOS_VINYL,  ATMOS_OFF,   0.10f, 0.10f, 0.88f, 0.03f, 0.00f, 0.26f, 0.14f, 0.34f, 0.16f, 0.24f },
    { PACK_NEOSOUL_RNB,"dangelo",    "Drunk Swing",   "[Soul] D'Angelo Drunk Pocket",    3, SCALE_NEOSOUL_GOSPEL, 80.f, 64.f, 44.f, KRHY_LAZY,        2, 5, GMODE_RESPONSE,   1, BSTYLE_DUB,       DSTYLE_DILLA,          ATMOS_VINYL,  ATMOS_FIRE,  0.18f, 0.12f, 0.76f, 0.03f, 0.00f, 0.22f, 0.22f, 0.38f, 0.20f, 0.28f },

    // ==================== PACK 3: UK GARAGE (2-STEP) & LIQUID DNB (5 Kits) ====================
    { PACK_UKG_DNB,    "ukg2step",   "London 2-Step", "[UKG] London 2-Step Garage",      7, SCALE_DORIAN,        132.f, 61.f, 24.f, KRHY_LIQUID_FLOAT,0, 6, GMODE_RESPONSE,   2, BSTYLE_DUB,       DSTYLE_UKG_2STEP,      ATMOS_VINYL,  ATMOS_OFF,   0.10f, 0.12f, 0.86f, 0.04f, 0.00f, 0.28f, 0.12f, 0.38f, 0.26f, 0.42f },
    { PACK_UKG_DNB,    "burialukg",  "Rainy UKG",     "[UKG] Rainy Midnight UKG",        0, SCALE_MINOR,         130.f, 63.f, 46.f, KRHY_SUSTAINED,  16, 4, GMODE_RESPONSE,   8, BSTYLE_ROOT,      DSTYLE_UKG_2STEP,      ATMOS_RAIN,   ATMOS_VINYL, 0.22f, 0.14f, 0.70f, 0.05f, 0.08f, 0.36f, 0.12f, 0.62f, 0.38f, 0.38f },
    { PACK_UKG_DNB,    "liquiddnb",  "Liquid DnB",    "[DnB] Hospital Liquid DnB",       5, SCALE_MAJOR,         172.f, 52.f, 18.f, KRHY_LIQUID_FLOAT,0, 4, GMODE_FINGERPICK, 8, BSTYLE_TRAP_808,  DSTYLE_LIQUID_DNB,     ATMOS_WIND,   ATMOS_OFF,   0.06f, 0.12f, 0.90f, 0.03f, 0.00f, 0.36f, 0.10f, 0.54f, 0.34f, 0.36f },
    { PACK_UKG_DNB,    "atmodnb",    "Sunset DnB",    "[DnB] Sunset Atmospheric DnB",    9, SCALE_DORIAN,        170.f, 52.f, 22.f, KRHY_SUSTAINED,  16, 1, GMODE_RESPONSE,   8, BSTYLE_ROOT5,     DSTYLE_LIQUID_DNB,     ATMOS_OCEAN,  ATMOS_OFF,   0.08f, 0.10f, 0.88f, 0.03f, 0.00f, 0.42f, 0.14f, 0.64f, 0.40f, 0.34f },
    { PACK_UKG_DNB,    "junglesoul", "Jungle Soul",   "[DnB] 90s Jungle Soul Rollers",   2, SCALE_NEOSOUL_GOSPEL,166.f, 53.f, 28.f, KRHY_LIQUID_FLOAT,14,1, GMODE_LICKS,      2, BSTYLE_DUB,       DSTYLE_LIQUID_DNB,     ATMOS_VINYL,  ATMOS_OFF,   0.14f, 0.14f, 0.82f, 0.04f, 0.08f, 0.32f, 0.14f, 0.46f, 0.30f, 0.32f },

    // ==================== PACK 4: SYNTHWAVE / 80S / NU-DISCO & FUNK (5 Kits) ====================
    { PACK_SYNTHWAVE_FUNK,"miami84", "Miami 1984",    "[80s] Miami Vice 1984",           9, SCALE_SYNTHWAVE_80S, 106.f, 50.f, 14.f, KRHY_SYNTH_ARP,  15, 4, GMODE_STRUM,      4, BSTYLE_SYNTH_8THS,DSTYLE_SYNTHWAVE_80S,  ATMOS_WIND,   ATMOS_OFF,   0.14f, 0.14f, 0.88f, 0.03f, 0.00f, 0.48f, 0.12f, 0.50f, 0.34f, 0.44f },
    { PACK_SYNTHWAVE_FUNK,"outrun",  "Outrun Drive",  "[80s] Outrun Night Drive",        0, SCALE_SYNTHWAVE_80S, 118.f, 50.f, 12.f, KRHY_SYNTH_ARP,   8, 4, GMODE_RESPONSE,   4, BSTYLE_SYNTH_8THS,DSTYLE_SYNTHWAVE_80S,  ATMOS_NIGHT,  ATMOS_OFF,   0.10f, 0.16f, 0.90f, 0.03f, 0.00f, 0.44f, 0.08f, 0.46f, 0.32f, 0.52f },
    { PACK_SYNTHWAVE_FUNK,"citypop", "Tokyo City Pop","[80s] Japanese Neo City Pop",     3, SCALE_CITYPOP,       104.f, 54.f, 24.f, KRHY_LAZY,        1, 7, GMODE_FUNK_CHANK, 6, BSTYLE_HOUSE,     DSTYLE_CITYPOP,        ATMOS_VINYL,  ATMOS_OFF,   0.10f, 0.10f, 0.90f, 0.03f, 0.00f, 0.42f, 0.16f, 0.38f, 0.22f, 0.28f },
    { PACK_SYNTHWAVE_FUNK,"nudisco", "Nu-Disco Funk", "[Funk] French Nu-Disco Slap",     7, SCALE_MIXOLYDIAN,    118.f, 55.f, 20.f, KRHY_HOUSE_STABS,14, 7, GMODE_FUNK_CHANK, 6, BSTYLE_HOUSE,     DSTYLE_SYNTHWAVE_80S,  ATMOS_OFF,    ATMOS_OFF,   0.04f, 0.12f, 0.92f, 0.03f, 0.00f, 0.32f, 0.10f, 0.32f, 0.18f, 0.46f },
    { PACK_SYNTHWAVE_FUNK,"chicfunk","Chic Nile Funk","[Funk] Chic Nile Guitar Groove",  4, SCALE_DORIAN,        112.f, 56.f, 22.f, KRHY_CHOP,        2, 7, GMODE_FUNK_CHANK, 6, BSTYLE_SYNC,      DSTYLE_CITYPOP,        ATMOS_VINYL,  ATMOS_OFF,   0.06f, 0.10f, 0.92f, 0.03f, 0.00f, 0.24f, 0.12f, 0.28f, 0.14f, 0.24f },

    // ==================== PACK 5: CINEMATIC / AMBIENT / FILM SCORING (5 Kits) ====================
    { PACK_CINEMATIC,  "hansstr",    "Cinematic Str", "[Cine] Ethereal Studio Strings",  2, SCALE_MINOR,          72.f, 50.f, 18.f, KRHY_SUSTAINED,   7, 3, GMODE_FINGERPICK, 3, BSTYLE_ROOT,      DSTYLE_HALFTIME,       ATMOS_WIND,   ATMOS_RAIN,  0.06f, 0.04f, 0.88f, 0.02f, 0.00f, 0.26f, 0.06f, 0.72f, 0.26f, 0.08f },
    { PACK_CINEMATIC,  "ghibli",     "Ghibli Piano",  "[Cine] Ghibli Piano & Harp",      5, SCALE_LYDIAN,         82.f, 52.f, 28.f, KRHY_SUSTAINED,   3, 0, GMODE_FINGERPICK, 0, BSTYLE_ROOT5,     DSTYLE_SLEEPY,         ATMOS_FOREST, ATMOS_RIVER, 0.08f, 0.04f, 0.88f, 0.02f, 0.00f, 0.22f, 0.04f, 0.64f, 0.24f, 0.06f },
    { PACK_CINEMATIC,  "nordicfelt", "Nordic Felt",   "[Cine] Nordic Una Corda Felt",    9, SCALE_MINOR,          68.f, 51.f, 34.f, KRHY_SUSTAINED,   3, 3, GMODE_FINGERPICK, 3, BSTYLE_ROOT,      DSTYLE_HALFTIME,       ATMOS_RAIN,   ATMOS_FIRE,  0.14f, 0.05f, 0.78f, 0.02f, 0.00f, 0.20f, 0.04f, 0.68f, 0.28f, 0.06f },
    { PACK_CINEMATIC,  "scifipad",   "Sci-Fi Cloud",  "[Cine] Sci-Fi Ambient Cloud",     0, SCALE_LYDIAN,         64.f, 50.f, 16.f, KRHY_SUSTAINED,  16, 4, GMODE_RESPONSE,   2, BSTYLE_ROOT,      DSTYLE_HALFTIME,       ATMOS_WIND,   ATMOS_OCEAN, 0.16f, 0.06f, 0.80f, 0.03f, 0.00f, 0.48f, 0.16f, 0.80f, 0.44f, 0.08f },
    { PACK_CINEMATIC,  "medieval",   "Medieval Harp", "[Cine] Medieval Fantasy Tavern",  2, SCALE_MEDIEVAL,       78.f, 54.f, 60.f, KRHY_SUSTAINED,  10, 0, GMODE_FINGERPICK, 3, BSTYLE_ROOT5,     DSTYLE_MEDIEVAL,       ATMOS_FIRE,   ATMOS_FOREST,0.10f, 0.05f, 0.82f, 0.03f, 0.00f, 0.16f, 0.04f, 0.56f, 0.22f, 0.08f },

    // ==================== PACK 6: MELODIC TRAP / BOOM-BAP / HIP-HOP (5 Kits) ====================
    { PACK_TRAP_HIPHOP,"meltrap",    "Melodic Trap",  "[Trap] Midnight Melodic Trap",    9, SCALE_DARK_TRAP,     140.f, 50.f, 16.f, KRHY_SUSTAINED,  17, 4, GMODE_FINGERPICK, 7, BSTYLE_TRAP_808,  DSTYLE_MELODIC_TRAP,   ATMOS_RAIN,   ATMOS_OFF,   0.10f, 0.14f, 0.88f, 0.03f, 0.00f, 0.24f, 0.06f, 0.46f, 0.26f, 0.30f },
    { PACK_TRAP_HIPHOP,"darkpiano",  "Dark Trap",     "[Trap] Dark Piano & 808 Glide",   0, SCALE_DARK_TRAP,     144.f, 50.f, 14.f, KRHY_LAZY,       17, 1, GMODE_RESPONSE,   7, BSTYLE_TRAP_808,  DSTYLE_MELODIC_TRAP,   ATMOS_NIGHT,  ATMOS_OFF,   0.12f, 0.16f, 0.86f, 0.03f, 0.00f, 0.20f, 0.04f, 0.48f, 0.28f, 0.34f },
    { PACK_TRAP_HIPHOP,"boombap90",  "90s Boom-Bap",  "[Hip-Hop] 90s NYC Boom-Bap",      5, SCALE_DORIAN,         90.f, 59.f, 36.f, KRHY_CHOP,        0, 1, GMODE_LICKS,      1, BSTYLE_SYNC,      DSTYLE_BOOMBAP,        ATMOS_VINYL,  ATMOS_OFF,   0.18f, 0.16f, 0.78f, 0.04f, 0.08f, 0.20f, 0.08f, 0.30f, 0.16f, 0.34f },
    { PACK_TRAP_HIPHOP,"cloudrap",   "Cloud Rap",     "[Trap] Ethereal Cloud Rap",       3, SCALE_MINOR,         136.f, 51.f, 20.f, KRHY_SUSTAINED,  16, 4, GMODE_FINGERPICK, 7, BSTYLE_TRAP_808,  DSTYLE_MELODIC_TRAP,   ATMOS_WIND,   ATMOS_VINYL, 0.18f, 0.10f, 0.82f, 0.03f, 0.00f, 0.42f, 0.14f, 0.62f, 0.38f, 0.28f },
    { PACK_TRAP_HIPHOP,"dubchill",   "Dub Reggae",    "[Hip-Hop] Dub Reggae One-Drop",   7, SCALE_MIXOLYDIAN,     76.f, 56.f, 40.f, KRHY_SKANK,       5, 2, GMODE_SKANK,      2, BSTYLE_DUB,       DSTYLE_DUB,            ATMOS_OCEAN,  ATMOS_VINYL, 0.16f, 0.12f, 0.76f, 0.03f, 0.00f, 0.22f, 0.18f, 0.52f, 0.56f, 0.20f }
}};

} // namespace tapechord
