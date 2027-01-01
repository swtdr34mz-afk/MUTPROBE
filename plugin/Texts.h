/* the tooltips and the short offline manual */
#pragma once
#include "SwtdHelp.h"
static const swtd::TipText kTips[] = {
    { "MUT", u8"Courage. Drive, resonance, and two filters that bend each other." },
    { "CUTOFF", u8"Where both filters start from." },
    { "RESO", u8"How much the filters sing." },
    { "FOLLOW", u8"The filters move with the level: right up, left down." },
    { "LFO", u8"How far the LFO moves the filters." },
    { "STEPS", u8"How far the sixteen steps move the filters." },
    { "EVOLVE", u8"How many steps mutate. Every fourth time round the pattern is itself again." },
    { "SPREAD", u8"Pulls the left and the right filter apart." },
    { "MIX", u8"Dry to wet." },
    { "DISPLAY", u8"Drag the rungs: each one is a step. White ones have mutated. Click the line below to switch." },
    { "PRESET", u8"Click: the list, save and folder. The arrows: the one before, the next." },
    { "PRO", u8"Every control. The same sound, only more knobs." },
};
static const swtd::ManLine kManual[] = {
    { 'P', u8"A dirty stereo filter with a pattern that mutates.", u8"" },
    { 'H', u8"Grow your first mutant", u8"" },
    { 'R', u8"STEP 1", u8"Load it on drums, a bass or a whole loop (maker swtdr34mz)." },
    { 'R', u8"STEP 2", u8"Drag the rungs in the display, set CUTOFF and STEPS." },
    { 'R', u8"STEP 3", u8"Turn up EVOLVE and let it run. Then turn up MUT, if you dare." },
    { 'H', u8"Good to know", u8"" },
    { 'P', u8"LOW KEEP leads everything under 110 Hz past the filters, so the kick stays. The mutations are the same every time at the same place of the song.", u8"" },
    { 'P', u8"Right-click a knob for MIDI Learn. Double-click: back to the default. Cmd/Ctrl-click: type a value. Shift while turning: fine.", u8"" },
    { 0, nullptr, nullptr },
};
