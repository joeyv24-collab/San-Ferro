#pragma once
// Written by tools/mksigns.py: where every sign sits in assets/signs.bin, and its board colour.
struct SignArt { short page, x, y, w, h; RGB bg; };
enum SignId : short {
    SG_GASP,    SG_PUMP_N_DUMP,    SG_258,    SG_HOCK_N_AWE,    SG_CARAT_N_STICK,    SG_FIRST_FAULT,
    SG_BEAN_COUNTERS,    SG_HOLY_FRIJOLE,    SG_SOUR_LOSER,    SG_DIM_N_DIMMER,    SG_MISFORTUNE,    SG_WET_NOODLE,
    SG_HAPPY_ENDINGS,    SG_GOT_CRABS,    SG_DISRUPTLY,    SG_SYNERGR,    SG_SCRAM,    SG_CLOSET_N_CO,
    SG_HIGH_STREET,    SG_NAMASTAY_RICH,    SG_FOGGEDABOUTIT,    SG_KALE_ME_NOW,    SG_SECOND_HAND,    SG_BALD_SPOT,
    SG_DIRTY_MONEY,    SG_WOOF_OVER_HEADS,    SG_LIQUID_ASSET,    SG_BARE_MARKET,    SG_BUZZ_WORD,    SG_PLAQUE_MARKET,
    SG_CRACK_HOUSE,    SG_BALLS_DEEP_BOBA,    SG_BAIL_MARY,    SG_TENDER_LOINS,    SG_TOURIST_TRAP,    SG_LUSTY_LADLE,
    SG_NOODLES,    SG_BAR,    SG_HOTEL,    SG_TACOS,    SG_XXX,    SG_PSYCHIC,
    SG_LIQUOR,    SG_TATTOO,    SG_MASSAGE,    SG_DONUTS,    SG_LOANS,    SG_PR_GASP,
    SG_PR_PUMP,    SG_P_GASP,    SG_P_PUMP,    SG_LEASE,    SG_CAN_GASP,    SG_CAN_PUMP,
    SG_WAYNO_S,    SG_GLYPHS,    SG_ALCATRASH,    SG_MAYOR,    SG_SCRATCH,    SG_MISSING,
    SG_BAND,    SG_YOGA,    SG_PILLS,    SG_CLUB,    SG_BRIDGE,    SG_AFFORD,
    SG_FIRED,    SG_WAYNO,    SG_BABY,    SG_BARE,    SG_FOG,    SG_BUTT,
    SG_PILL,    SG_BISON,    SG_SEALION,    SG_SLIP,    SG_CUTE,    SG_SHOEBOX,
    SG_BOBA,    SG_R_SOUR,    SG_R_258,    SG_R_JUMP,
    SG_COUNT
};
static const SignArt SIGNS[SG_COUNT] = {
    {0, 0, 0, 256, 64, {15, 107, 79}},   // SG_GASP
    {0, 256, 0, 256, 64, {23, 19, 43}},   // SG_PUMP_N_DUMP
    {0, 512, 0, 256, 64, {232, 65, 44}},   // SG_258
    {0, 768, 0, 256, 64, {217, 165, 32}},   // SG_HOCK_N_AWE
    {0, 0, 64, 256, 64, {58, 18, 80}},   // SG_CARAT_N_STICK
    {0, 256, 64, 256, 64, {36, 64, 122}},   // SG_FIRST_FAULT
    {0, 512, 64, 256, 64, {59, 36, 24}},   // SG_BEAN_COUNTERS
    {0, 768, 64, 256, 64, {28, 154, 140}},   // SG_HOLY_FRIJOLE
    {0, 0, 128, 256, 64, {243, 226, 189}},   // SG_SOUR_LOSER
    {0, 256, 128, 256, 64, {179, 22, 31}},   // SG_DIM_N_DIMMER
    {0, 512, 128, 256, 64, {246, 199, 51}},   // SG_MISFORTUNE
    {0, 768, 128, 256, 64, {18, 57, 92}},   // SG_WET_NOODLE
    {0, 0, 192, 256, 64, {107, 31, 58}},   // SG_HAPPY_ENDINGS
    {0, 256, 192, 256, 64, {29, 127, 184}},   // SG_GOT_CRABS
    {0, 512, 192, 256, 64, {91, 43, 224}},   // SG_DISRUPTLY
    {0, 768, 192, 256, 64, {244, 244, 246}},   // SG_SYNERGR
    {0, 0, 256, 256, 64, {199, 255, 61}},   // SG_SCRAM
    {0, 256, 256, 256, 64, {217, 201, 168}},   // SG_CLOSET_N_CO
    {0, 512, 256, 256, 64, {23, 82, 47}},   // SG_HIGH_STREET
    {0, 768, 256, 256, 64, {243, 214, 222}},   // SG_NAMASTAY_RICH
    {0, 0, 320, 256, 64, {83, 104, 127}},   // SG_FOGGEDABOUTIT
    {0, 256, 320, 256, 64, {169, 214, 75}},   // SG_KALE_ME_NOW
    {0, 512, 320, 256, 64, {224, 113, 58}},   // SG_SECOND_HAND
    {0, 768, 320, 256, 64, {233, 230, 218}},   // SG_BALD_SPOT
    {0, 0, 384, 256, 64, {56, 182, 216}},   // SG_DIRTY_MONEY
    {0, 256, 384, 256, 64, {77, 134, 198}},   // SG_WOOF_OVER_HEADS
    {0, 512, 384, 256, 64, {16, 43, 36}},   // SG_LIQUID_ASSET
    {0, 768, 384, 256, 64, {42, 12, 34}},   // SG_BARE_MARKET
    {0, 0, 448, 256, 64, {240, 58, 132}},   // SG_BUZZ_WORD
    {0, 256, 448, 256, 64, {27, 143, 134}},   // SG_PLAQUE_MARKET
    {0, 512, 448, 256, 64, {32, 36, 46}},   // SG_CRACK_HOUSE
    {0, 768, 448, 256, 64, {181, 138, 230}},   // SG_BALLS_DEEP_BOBA
    {0, 0, 512, 256, 64, {242, 179, 33}},   // SG_BAIL_MARY
    {0, 256, 512, 256, 64, {247, 236, 228}},   // SG_TENDER_LOINS
    {0, 512, 512, 256, 64, {240, 138, 36}},   // SG_TOURIST_TRAP
    {0, 768, 512, 256, 64, {138, 22, 38}},   // SG_LUSTY_LADLE
    {0, 0, 576, 64, 192, {143, 15, 26}},   // SG_NOODLES
    {0, 64, 576, 64, 192, {18, 32, 58}},   // SG_BAR
    {0, 128, 576, 64, 192, {58, 20, 48}},   // SG_HOTEL
    {0, 192, 576, 64, 192, {15, 95, 88}},   // SG_TACOS
    {0, 256, 576, 64, 192, {42, 12, 34}},   // SG_XXX
    {0, 320, 576, 64, 192, {44, 26, 94}},   // SG_PSYCHIC
    {0, 384, 576, 64, 192, {18, 61, 34}},   // SG_LIQUOR
    {0, 448, 576, 64, 192, {22, 22, 28}},   // SG_TATTOO
    {0, 512, 576, 64, 192, {13, 58, 78}},   // SG_MASSAGE
    {0, 576, 576, 64, 192, {122, 42, 82}},   // SG_DONUTS
    {0, 960, 576, 64, 192, {29, 74, 42}},   // SG_LOANS
    {0, 640, 576, 96, 192, {232, 228, 216}},   // SG_PR_GASP
    {0, 736, 576, 96, 192, {42, 34, 80}},   // SG_PR_PUMP
    {0, 832, 576, 64, 96, {23, 147, 106}},   // SG_P_GASP
    {0, 896, 576, 64, 96, {52, 42, 102}},   // SG_P_PUMP
    {0, 832, 672, 128, 96, {246, 241, 226}},   // SG_LEASE
    {0, 0, 768, 288, 192, {23, 147, 106}},   // SG_CAN_GASP
    {0, 288, 768, 288, 192, {29, 24, 56}},   // SG_CAN_PUMP
    {0, 0, 960, 256, 64, {242, 251, 246}},   // SG_WAYNO_S
    {0, 256, 960, 320, 64, {18, 112, 78}},   // SG_GLYPHS
    {0, 576, 768, 112, 128, {240, 132, 44}},   // SG_ALCATRASH
    {0, 688, 768, 112, 128, {244, 236, 216}},   // SG_MAYOR
    {0, 800, 768, 112, 128, {42, 99, 200}},   // SG_SCRATCH
    {0, 912, 768, 112, 128, {246, 241, 226}},   // SG_MISSING
    {0, 576, 896, 112, 128, {255, 210, 58}},   // SG_BAND
    {0, 688, 896, 112, 128, {247, 200, 214}},   // SG_YOGA
    {0, 800, 896, 112, 128, {22, 36, 74}},   // SG_PILLS
    {0, 912, 896, 112, 128, {26, 10, 46}},   // SG_CLUB
    {1, 0, 0, 341, 170, {110, 196, 238}},   // SG_BRIDGE
    {1, 341, 0, 341, 170, {247, 242, 228}},   // SG_AFFORD
    {1, 682, 0, 341, 170, {91, 43, 224}},   // SG_FIRED
    {1, 0, 170, 341, 170, {223, 243, 240}},   // SG_WAYNO
    {1, 341, 170, 341, 170, {28, 154, 140}},   // SG_BABY
    {1, 682, 170, 341, 170, {42, 12, 34}},   // SG_BARE
    {1, 0, 340, 341, 170, {143, 163, 181}},   // SG_FOG
    {1, 341, 340, 341, 170, {255, 154, 90}},   // SG_BUTT
    {1, 682, 340, 341, 170, {18, 58, 138}},   // SG_PILL
    {1, 0, 510, 341, 170, {140, 192, 106}},   // SG_BISON
    {1, 341, 510, 341, 170, {42, 154, 208}},   // SG_SEALION
    {1, 682, 510, 341, 170, {255, 210, 58}},   // SG_SLIP
    {1, 0, 680, 341, 170, {244, 244, 246}},   // SG_CUTE
    {1, 341, 680, 341, 170, {233, 220, 192}},   // SG_SHOEBOX
    {1, 682, 680, 341, 170, {181, 138, 230}},   // SG_BOBA
    {1, 0, 850, 341, 170, {192, 64, 46}},   // SG_R_SOUR
    {1, 341, 850, 341, 170, {232, 65, 44}},   // SG_R_258
    {1, 682, 850, 341, 170, {47, 111, 138}},   // SG_R_JUMP
};
// the street name letters: left edge, top and width of each printable character, in atlas pixels
struct SignGlyph { float x, y, w; };
static const SignGlyph GLYPH[64] = {   // from space
{462.2f, 981.0f, 5.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f},
{446.9f, 981.0f, 13.9f}, {423.8f, 981.0f, 5.4f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f},
{0.0f, 0.0f, 0.0f}, {430.6f, 981.0f, 7.0f}, {439.0f, 981.0f, 6.5f}, {0.0f, 0.0f, 0.0f}, {297.8f, 981.0f, 11.2f}, {310.4f, 981.0f, 11.2f},
{323.0f, 981.0f, 11.2f}, {335.6f, 981.0f, 11.2f}, {348.2f, 981.0f, 11.2f}, {360.8f, 981.0f, 11.2f}, {373.4f, 981.0f, 11.2f}, {386.0f, 981.0f, 11.2f},
{398.6f, 981.0f, 11.2f}, {411.2f, 981.0f, 11.2f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f},
{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, {258.0f, 960.0f, 12.4f}, {271.8f, 960.0f, 12.2f}, {285.4f, 960.0f, 11.8f},
{298.6f, 960.0f, 13.2f}, {313.2f, 960.0f, 11.0f}, {325.6f, 960.0f, 11.0f}, {338.0f, 960.0f, 13.1f}, {352.5f, 960.0f, 13.3f}, {367.2f, 960.0f, 6.4f},
{375.0f, 960.0f, 6.4f}, {382.8f, 960.0f, 12.4f}, {396.6f, 960.0f, 10.3f}, {408.3f, 960.0f, 15.7f}, {425.4f, 960.0f, 13.3f}, {440.1f, 960.0f, 13.5f},
{455.0f, 960.0f, 11.8f}, {468.2f, 960.0f, 13.5f}, {483.1f, 960.0f, 12.3f}, {496.8f, 960.0f, 11.6f}, {509.8f, 960.0f, 11.0f}, {522.2f, 960.0f, 13.0f},
{536.6f, 960.0f, 12.4f}, {550.4f, 960.0f, 17.3f}, {258.0f, 981.0f, 12.3f}, {271.7f, 981.0f, 11.6f}, {284.7f, 981.0f, 11.7f}, {0.0f, 0.0f, 0.0f},
{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, };
