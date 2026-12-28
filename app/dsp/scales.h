/* SPDX-License-Identifier: GPL-3.0-only, Copyright (C) 2026 Donald Natale. Made by tools/gen_scales.py: edit that, not this. */
#pragma once
#define NMODE 23u
#define NVEIL 14u
#define NKNOWN 29u
#define SIZE_MIN 4u
#define SIZE_MAX_ 37u
typedef struct { const char *name, *brief; uint8_t n, s[12], deg[12]; uint16_t veils; } mode_t_;   /* steps over the root; the degree of each; bit v: VEIL[v] leaves a real scale */
static const mode_t_ MODE[NMODE] = {
    {"Lydian", "LYDIAN", 7, {0, 2, 4, 6, 7, 9, 11}, {1, 2, 3, 4, 5, 6, 7}, 0x0D4D},
    {"Major", "MAJOR", 7, {0, 2, 4, 5, 7, 9, 11}, {1, 2, 3, 4, 5, 6, 7}, 0x1F9F},
    {"Mixolydian", "MIXOLYD", 7, {0, 2, 4, 5, 7, 9, 10}, {1, 2, 3, 4, 5, 6, 7}, 0x3FAF},
    {"Dorian", "DORIAN", 7, {0, 2, 3, 5, 7, 9, 10}, {1, 2, 3, 4, 5, 6, 7}, 0x3C3F},
    {"Natural Minor", "MINOR", 7, {0, 2, 3, 5, 7, 8, 10}, {1, 2, 3, 4, 5, 6, 7}, 0x2F3F},
    {"Phrygian", "PHRYGIAN", 7, {0, 1, 3, 5, 7, 8, 10}, {1, 2, 3, 4, 5, 6, 7}, 0x3A31},
    {"Locrian", "LOCRIAN", 7, {0, 1, 3, 5, 6, 8, 10}, {1, 2, 3, 4, 5, 6, 7}, 0x2801},
    {"Harmonic Minor", "HARM MIN", 7, {0, 2, 3, 5, 7, 8, 11}, {1, 2, 3, 4, 5, 6, 7}, 0x033F},
    {"Hijaz", "HIJAZ", 7, {0, 1, 4, 5, 7, 8, 10}, {1, 2, 3, 4, 5, 6, 7}, 0x3A35},
    {"Dorian #4", "DOR #4", 7, {0, 2, 3, 6, 7, 9, 10}, {1, 2, 3, 4, 5, 6, 7}, 0x0409},
    {"Harmonic Major", "HARM MAJ", 7, {0, 2, 4, 5, 7, 8, 11}, {1, 2, 3, 4, 5, 6, 7}, 0x0EA5},
    {"Melodic Minor", "MEL MIN", 7, {0, 2, 3, 5, 7, 9, 11}, {1, 2, 3, 4, 5, 6, 7}, 0x1007},
    {"Lydian Dominant", "LYD DOM", 7, {0, 2, 4, 6, 7, 9, 10}, {1, 2, 3, 4, 5, 6, 7}, 0x0509},
    {"Lydian Augmented", "LYD AUG", 7, {0, 2, 4, 6, 8, 9, 11}, {1, 2, 3, 4, 5, 6, 7}, 0x0041},
    {"Double Harmonic", "DBL HARM", 7, {0, 1, 4, 5, 7, 8, 11}, {1, 2, 3, 4, 5, 6, 7}, 0x1A01},
    {"Hungarian Minor", "HUNG MIN", 7, {0, 2, 3, 6, 7, 8, 11}, {1, 2, 3, 4, 5, 6, 7}, 0x0109},
    {"Hungarian Major", "HUNG MAJ", 7, {0, 3, 4, 6, 7, 9, 10}, {1, 2, 3, 4, 5, 6, 7}, 0x0001},
    {"Arabian", "ARABIAN", 7, {0, 2, 4, 5, 6, 8, 10}, {1, 2, 3, 4, 5, 6, 7}, 0x0009},
    {"Persian", "PERSIAN", 7, {0, 1, 4, 5, 6, 8, 11}, {1, 2, 3, 4, 5, 6, 7}, 0x0001},
    {"Whole Tone", "WHOLE", 6, {0, 2, 4, 6, 8, 10}, {1, 2, 3, 4, 5, 7}, 0x0001},
    {"Half Whole Dim", "DIMIN", 8, {0, 1, 3, 4, 6, 7, 9, 10}, {1, 2, 3, 3, 4, 5, 6, 7}, 0x0011},
    {"Blues", "BLUES", 6, {0, 3, 5, 6, 7, 10}, {1, 3, 4, 5, 5, 7}, 0x0001},
    {"Chromatic", "CHROMATIC", 12, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}, {1, 2, 2, 3, 3, 4, 5, 5, 6, 6, 7, 7}, 0x0001},
};
typedef struct { const char *name; uint8_t hides; } veil_t;   /* bit d: the notes of degree d are hidden */
static const veil_t VEIL[NVEIL] = {
    {"none", 0x00},
    {"7", 0x80},
    {"6", 0x40},
    {"4", 0x10},
    {"2", 0x04},
    {"3", 0x08},
    {"5", 0x20},
    {"6 7", 0xC0},
    {"4 7", 0x90},
    {"2 7", 0x84},
    {"4 6", 0x50},
    {"2 6", 0x44},
    {"3 7", 0x88},
    {"3 6", 0x48},
};
typedef struct { const char *name; uint16_t set; } known_t;   /* bit s: the note s steps over the root */
static const known_t KNOWN[NKNOWN] = {
    {"Celtic Minor", 0x4AD},
    {"Integral", 0x58D},
    {"La Sirena", 0x68D},
    {"Avalon", 0x5A9},
    {"Milkyway", 0x2B5},
    {"Aegean", 0x8D1},
    {"Nordlys", 0x8D5},
    {"Onoleo", 0x1B1},
    {"Pygmy", 0x48D},
    {"Akebono", 0x1A3},
    {"Major Pentatonic", 0x295},
    {"Minor Pentatonic", 0x4A9},
    {"Suspended", 0x4A5},
    {"Hirajoshi", 0x18D},
    {"In Sen", 0x4A3},
    {"Iwato", 0x463},
    {"Kurd", 0x5AD},
    {"Sabye", 0xAB5},
    {"Ursa Minor", 0x1AD},
    {"Low Pygmy", 0x1A9},
    {"Ysha Savita", 0x8B5},
    {"Raga Desya", 0xA95},
    {"Oxalis", 0x2B1},
    {"Paradise", 0x895},
    {"Melog Selisir", 0x8B1},
    {"Raga Desh", 0x4B1},
    {"Saladin", 0x4B3},
    {"Sahara", 0x5A3},
    {"Kokin Choshi", 0x469},
};
