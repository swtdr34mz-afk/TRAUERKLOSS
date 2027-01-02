/* the offline manual of TRAUERKLOSS */
#pragma once
#include "SwtdHelp.h"

static const swtd::ManLine kManual[] = {
    { 'P', "Three duduks, the weeping reed pipe of Armenia. Everything is calculated while you play, by a player who never holds a note the same way twice.", "" },
    { 'H', "A lament in 10 seconds", "" },
    { 'R', "STEP 1 SCALE is on", "Only tones of the scale come out of the keyboard, quarter tones included. Switch it off for all twelve." },
    { 'R', "STEP 2 Pick the scale", "Click the middle of the heavy drop for the scale, a name or a small drop for the root. WHITE KEYS puts the seven tones on the white keys, C is the root." },
    { 'R', "STEP 3 Bind the notes", "Hold a key and press the next one: a finger opens or closes a hole, quick and precise. SLIDE makes it glide." },
    { 'R', "STEP 4 Hold a note", "It starts covered, opens, and now and then the lip gives way: it sobs. That happens by itself, on any keyboard. LIFE sets how much, the mod wheel gives more." },
    { 'R', "STEP 5 Turn up DAM", "A second player joins and holds the root for as long as you play." },
    { 'R', "STEP 6 Breathe", "BREATH under the reed: click it and choose what blows, aftertouch, mod wheel, breath controller (CC 2), CC 11, or Learn any other. Then it alone decides, from silence to full. AUTO: velocity, with pressure, CC 2 and CC 11 on top." },
    { 'R', "SPLIT Three duduks, one keyboard", "On: DUDUK plays from F#3, LOW from C#3, BASS below, and a bound line goes from one to the next. Click the reed to play one alone." },
    { 'H', "MPE keyboards", "" },
    { 'P', "Switch MPE on and set the keyboard's bend range to 48. Your bends stay free, only the note you land on belongs to the scale.", "" },
    { 'H', "Concert pitch", "" },
    { 'R', "TUNING (A4)", "440 Hz is the standard. Click ? and then Tuning for 432 Hz or any other concert pitch from 400 to 480 Hz. It's saved with your project. While M1CR0 or another MTS-ESP master runs, the master sets the tuning." },
    { 'H', "Thanks", "" },
    { 'P', "The colour was measured on free recordings of real duduks, no recording is inside. Who made them stands in the readme.", "" },
    { 0, nullptr, nullptr },   /* the end: without it the manual reads on behind the list */
};
