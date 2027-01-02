/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (TRAUERKLOSS) */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "duduk.h"
#include "maqam.h"
#include "SwtdMidiLearn.h"
#include "SwtdTuning.h"

namespace tkp {
enum Param { INST, REED, AIR, LIFE, VIB, RATE, SLIDE, WOOD, WARM, DAM, ROOM, SIZE, VOL, MPE, SCALE, WHITE, MAQAM, ROOT, SPLIT, NPARAM };
inline bool isSwitch(int p) { return p == MPE || p == SCALE || p == WHITE || p == SPLIT; }
enum { NINSTR = tk::alive::NA };
inline const char *instName(int i) { return tk::alive::NAME[i]; }
inline const char *noteName(int pc) { static const char *const N[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; return N[((pc % 12) + 12) % 12]; }
juce::String shownAs(int param, float value);
inline bool ofTheSound(int p) { return p < VOL || p == SPLIT; }        /* the scale and its root belong to the piece, not to the sound */
struct Def { const char *id, *name; float lo, hi, def; const char *unit; };
/* the start values = INIT = the second listening example, the approved sound (25.12.2026); DAM off */
inline const Def DEF[NPARAM] = {
    { "inst", "INSTRUMENT", 0, NINSTR - 1, tk::alive::DUDUK, "" }, { "reed", "REED", 0, 1, .80f, "" },
    { "air", "AIR", 0, 1, .50f, "" }, { "life", "LIFE", 0, 1, .72f, "" }, { "vib", "VIBRATO", 0, 1, .62f, "" }, { "rate", "RATE", 3, 7, 5.6f, "Hz" },
    { "slide", "SLIDE", 0, 1, 0, "" }, { "wood", "WOOD", 0, 1, .80f, "" }, { "warm", "WARM", 0, 1, .28f, "" }, { "dam", "DAM", 0, 1, 0, "" },
    { "room", "ROOM", 0, 1, .22f, "" }, { "size", "SIZE", 0, 1, .50f, "" }, { "vol", "VOLUME", -30, 12, 0, "dB" }, { "mpe", "MPE", 0, 1, 1, "" },
    { "scale", "SCALE", 0, 1, 1, "" }, { "white", "WHITE KEYS", 0, 1, 0, "" }, { "maqam", "MAQAM", 0, maqam::NSCALES - 1, 0, "" }, { "root", "ROOT", 0, 11, 2, "" }, { "split", "SPLIT", 0, 1, 1, "" } };
/* SPLIT: every tone goes to the highest duduk that can really play it: DUDUK from F#3, LOW DUDUK from C#3, BASS DUDUK below */
inline int dudukFor(int key) { for (int i = 0; i < NINSTR; i++) if (key >= tk::alive::BOTTOM[i]) return i; return NINSTR - 1; }
/* BREATH, what blows the instrument: AUTO (velocity, and pressure, CC 2 and CC 11 on top), AFTERTOUCH alone, or one CC alone. It belongs to the player's controller, so it is kept with the project and not with a sound */
enum { BREATH_TOUCH = -2, BREATH_AUTO = -1 };
juce::String breathName(int by);
inline bool canBlow(int cc) { return cc > 0 && cc < 120 && cc != 32 && cc != 6 && cc != 38 && cc != 64 && !(cc >= 96 && cc <= 101); }
struct Set { int p; float v; };
struct Preset { const char *name; std::vector<Set> set; };
inline const std::vector<Preset> &presets()
{
    static const std::vector<Preset> p {
        { "INIT", { { SCALE, 1 } } },
        /* alone with the one who holds the tone, close, hard and untamed */
        { "LAST CANDLE", { { INST, tk::alive::DUDUK }, { REED, .74f }, { AIR, .46f }, { LIFE, .84f }, { VIB, .70f }, { RATE, 5.3f }, { SLIDE, .08f }, { WOOD, .72f }, { WARM, .36f }, { DAM, .62f }, { ROOM, .34f }, { SIZE, .66f }, { SPLIT, 0 } } },
        /* low and covered, slow to open, every change a small slide */
        { "EMPTY CHAIR", { { INST, tk::alive::LOW_DUDUK }, { REED, .52f }, { AIR, .62f }, { LIFE, .55f }, { VIB, .48f }, { RATE, 4.8f }, { SLIDE, .20f }, { WOOD, .55f }, { WARM, .58f }, { DAM, 0 }, { ROOM, .40f }, { SIZE, .72f }, { SPLIT, 0 } } },
        /* the bass: the reed beats, the wood growls, dry */
        { "DEEP WATER", { { INST, tk::alive::BASS_DUDUK }, { REED, .92f }, { AIR, .50f }, { LIFE, .66f }, { VIB, .40f }, { RATE, 4.6f }, { SLIDE, .04f }, { WOOD, .90f }, { WARM, .34f }, { DAM, .40f }, { ROOM, .20f }, { SIZE, .60f }, { SPLIT, 0 } } } };
    return p;
}
}
class TrauerklossProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    swtd::MidiLearn midiLearn;
    swtd::Tuning tuning;                                                /* A4, or M1CR0 / another MTS-ESP master */
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    TrauerklossProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "TRAUERKLOSS"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    bool supportsMPE() const override { return true; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return (int)tkp::presets().size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override { return i >= 0 && i < getNumPrograms() ? tkp::presets()[(size_t)i].name : ""; }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    juce::RangedAudioParameter *param(int p) const { return params[p]; }
    float value(int p) const { return raw[p]->load(); }
    uint32_t sounding() const { return tones.load(); }               /* the quarter tones that sound right now, one bit each, C = 0 */
    float breathOf(int i) const { return breathShown[i].load(); }       /* for the picture: how hard each of the three is blown */
    int playing() const { return instShown.load(); }                   /* and which one played last (SPLIT) */
    int beat() const { return blocks.load(); }                         /* counts the blocks: a host that stops asking for sound leaves everything else as it was */
    float trembling() const { return vibShown.load(); }                /* the vibrato, -1 to 1 */
    int sobbed() const { return sobs.load(); }                         /* counts the sobs: a tear falls */
    bool droning() const { return damShown.load(); }
    juce::String userName() const { const juce::ScopedLock l(nameLock); return user; }
    void setUserName(const juce::String &n) { const juce::ScopedLock l(nameLock); user = n; }
    int breathBy() const { return by.load(); }
    void setBreath(int b) { learning = false; blownShown = -1.f; by = b == tkp::BREATH_TOUCH || b == tkp::BREATH_AUTO || tkp::canBlow(b) ? b : tkp::BREATH_AUTO; }
    void learnBreath(bool on) { learning = on; }                        /* the next CC that moves is the breath */
    bool learnsBreath() const { return learning.load(); }
    float blownNow() const { return blownShown.load(); }               /* what the chosen CC says, -1: none chosen or it never moved */
    double uiScale = 0.0;
    std::atomic<int> program { 0 };
    juce::AudioProcessorValueTreeState apvts;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handle(const juce::MidiMessage &);
    void press(int note, float vel, int ch); void lift(int note);
    void play(int note, float vel, int ch); void stop(int note);
    int wanted() const { return value(tkp::SPLIT) > .5f ? -1 : juce::roundToInt(value(tkp::INST)); }      /* which duduk plays; -1: each key its own */
    int dudukOf(int key) const { return instNow < 0 ? tkp::dudukFor(key) : instNow; }
    void holdTone();
    bool breathe(const juce::MidiMessage &);
    void silence(); void choose(); void controls(); void render(float *, float *, int);
    void tellScale();
    tk::alive::Players solo, dam; int damKey = -1; float damLeft = 0, damLevel = 0; maqam::Tone tone[128] {}; std::atomic<uint32_t> tones { 0 };
    struct Down { int note = 0; float vel = 0; int ch = 1; };
    Down held[32]; int nheld = 0; bool pedal = false, waits[128] {}, isDown[128] {}; int soloNote = -1, instNow = 0;
    float cc2 = 1, cc11 = 1, wheel = 0, press1 = 0, vol = 1, exprNow = 1, ease = 1; int untilControls = 0;
    std::atomic<int> by { tkp::BREATH_AUTO }; std::atomic<bool> learning { false }; std::atomic<float> blownShown { -1 }; int byWas = tkp::BREATH_AUTO; float blowTo = -1, blowNow = -1;
    juce::RangedAudioParameter *params[tkp::NPARAM] {}; std::atomic<float> *raw[tkp::NPARAM] {};
    std::atomic<float> breathShown[3] {}, vibShown { 0 }; std::atomic<int> instShown { 0 }, sobs { 0 }, blocks { 0 }; std::atomic<bool> damShown { false }; int eventBefore = 0;
    juce::CriticalSection nameLock; juce::String user; std::vector<float> L, R;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrauerklossProcessor)
};
