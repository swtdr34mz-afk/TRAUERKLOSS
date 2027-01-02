/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (TRAUERKLOSS) */
#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace tkp;
namespace al = tk::alive;

juce::String tkp::shownAs(int p, float v)
{
    if (p == INST) return instName(juce::jlimit(0, NINSTR - 1, juce::roundToInt(v)));
    if (isSwitch(p)) return v > .5f ? "ON" : "OFF";
    if (p == MAQAM) return maqam::SCALES[juce::jlimit(0, maqam::NSCALES - 1, juce::roundToInt(v))].name;
    if (p == ROOT) return noteName(juce::roundToInt(v));
    if (p == VOL) return (v > .05f ? "+" : "") + juce::String(v, 1) + " dB";
    if (p == RATE) return juce::String(v, 1) + " Hz";
    return juce::String(juce::roundToInt(v * 100));
}
juce::String tkp::breathName(int b) { return b == BREATH_AUTO ? "AUTO" : b == BREATH_TOUCH ? "AFTERTOUCH" : b == 1 ? "MOD WHEEL" : "CC " + juce::String(b); }
juce::AudioProcessorValueTreeState::ParameterLayout TrauerklossProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int p = 0; p < NPARAM; p++) {
        auto &d = DEF[p]; const juce::ParameterID id { d.id, 1 }; const auto name = juce::String(d.name).toLowerCase();
        if (p == INST || p >= MPE) { juce::StringArray a; for (int i = 0; i <= (int)d.hi; i++) a.add(shownAs(p, (float)i)); l.add(std::make_unique<juce::AudioParameterChoice>(id, name, a, (int)d.def)); continue; }
        l.add(std::make_unique<juce::AudioParameterFloat>(id, name, juce::NormalisableRange<float>(d.lo, d.hi), d.def, juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([p](float v, int) { return shownAs(p, v); })
            .withValueFromStringFunction([p](const juce::String &t) { return t.getFloatValue() * (p == VOL || p == RATE ? 1.f : .01f); })));
    }
    return l;
}
TrauerklossProcessor::TrauerklossProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "TRAUERKLOSS", layout())
{
    for (int p = 0; p < NPARAM; p++) { params[p] = apvts.getParameter(DEF[p].id); raw[p] = apvts.getRawParameterValue(DEF[p].id); }
}
bool TrauerklossProcessor::isBusesLayoutSupported(const BusesLayout &l) const { auto o = l.getMainOutputChannelSet(); return o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo(); }
void TrauerklossProcessor::prepareToPlay(double sr, int block)
{
    solo = al::Players();
    solo.prepare((float)sr); solo.s.mono = true;
    solo.s.volume = .24f; dam = al::Players(); dam.prepare((float)sr); dam.s.mono = true; dam.s.volume = .24f; dam.across = true; damKey = -1; damLeft = damLevel = 0;
    nheld = 0; soloNote = -1; pedal = false; for (auto &t : tone) t = { false, 0, 0, -1 }; std::fill(std::begin(waits), std::end(waits), false); std::fill(std::begin(isDown), std::end(isDown), false);
    cc2 = cc11 = 1; wheel = press1 = 0; ease = 1; untilControls = 0; vol = juce::Decibels::decibelsToGain(value(VOL), -30.0f);
    instNow = wanted(); solo.across = instNow < 0;
    L.assign((size_t)juce::jmax(block, 512), 0.f); R = L; setLatencySamples((int)(sr * .003));
}
void TrauerklossProcessor::controls()
{
    auto g = [](float &a, float b) { a += (b - a) * .10f; };
    const float target = juce::jlimit(0.f, 1.f, cc2 * cc11); g(exprNow, target);
    tellScale(); { auto *q = &solo; auto &s = q->s; g(s.air, value(AIR)); g(s.life, value(LIFE)); g(s.vib, value(VIB)); g(q->wheel, wheel); g(s.vibHz, value(RATE)); s.slide = value(SLIDE); g(s.wood, value(WOOD)); g(s.reed, value(REED)); g(s.warm, value(WARM)); g(s.room, value(ROOM)); g(s.size, value(SIZE)); q->expr = exprNow; q->pushKey = press1; q->mpe = value(MPE) > .5f; }
    /* one chosen controller blows: nothing else does, and the mod wheel does not make him wilder while it is the breath. Until it has moved once the velocity plays, so that nobody sits before a silent instrument */
    const int b = by.load(); if (b != byWas) { byWas = b; blowTo = blowNow = -1; }
    if (b != BREATH_AUTO) { solo.expr = 1; if (b == 1) g(solo.wheel, 0); if (blowTo >= 0) { if (blowNow < 0) blowNow = blowTo; g(blowNow, blowTo); if (blowTo <= 0 && blowNow < 1e-3f) blowNow = 0; } }
    solo.blown = b >= 0 ? blowNow : -1; solo.touchOnly = b == BREATH_TOUCH; blownShown = b >= 0 ? blowTo : -1.f;
    holdTone();
}
/* the chosen CC, on any channel; it comes before everything else that listens to CCs. True: it was the breath */
bool TrauerklossProcessor::breathe(const juce::MidiMessage &m)
{
    if (!m.isController()) return false;
    const int cc = m.getControllerNumber(); if (learning.load() && canBlow(cc)) { by = cc; learning = false; }
    const int b = by.load(); if (b < 0 || cc != b) return false;
    if (b != byWas) { byWas = b; blowNow = -1; } blowTo = (float)m.getControllerValue() / 127.f; return true;
}
/* which neighbours a finger may brush: the tones of the scale; without one the player goes by what was just played */
void TrauerklossProcessor::tellScale()
{
    const bool on = value(SCALE) > .5f; const auto &sc = maqam::SCALES[juce::jlimit(0, maqam::NSCALES - 1, juce::roundToInt(value(MAQAM)))]; const float root = value(ROOT);
    solo.nSteps = on ? 7 : 0; dam.nSteps = 0; for (int i = 0; i < 7; i++) solo.steps[i] = std::fmod(root + (sc.c[i] + sc.root) * .01f + 12.f, 12.f);
}
/* DAM: beside the one who plays the melody sits a second one, who holds the ROOT for as long as it lasts and never seems to breathe (he breathes in through the nose while the cheeks go on).
 * He comes in with the first tone and stays a moment after the last. */
void TrauerklossProcessor::holdTone()
{
    const float want = value(DAM); damLevel += (want - damLevel) * .02f; if (want < .004f && damLevel < .002f) damLevel = 0;
    if (nheld > 0) damLeft = 1.1f; else damLeft = juce::jmax(0.f, damLeft - 32.f / (float)getSampleRate());
    const bool on = want > .004f && damLeft > 0; const auto &sc = maqam::SCALES[juce::jlimit(0, maqam::NSCALES - 1, juce::roundToInt(value(MAQAM)))]; const int key = on ? 48 + juce::roundToInt(value(ROOT)) : -1;
    if (key != damKey) { if (key < 0) dam.noteOff(damKey); else dam.noteOn(key, .52f, dudukFor(key), 1, value(SCALE) > .5f ? sc.root : 0.f); damKey = key; }
    auto &s = dam.s; s.air = .8f * value(AIR); s.life = .10f; s.vib = .10f; s.vibHz = 4.6f; s.slide = .15f; s.wood = value(WOOD); s.reed = .35f + .35f * value(REED); s.warm = juce::jmin(1.f, .25f + value(WARM)); s.room = juce::jmin(1.f, .12f + value(ROOM)); s.size = value(SIZE); dam.expr = 1; dam.wheel = 0; dam.pushKey = 0; dam.mpe = false;
}
/* another instrument: before the block's notes, so that the first one already belongs to it */
void TrauerklossProcessor::choose() { const int in = wanted(); if (in != instNow) { silence(); instNow = in; solo.across = in < 0; } }
void TrauerklossProcessor::silence() { solo.allOff(); damLeft = 0; nheld = 0; soloNote = -1; for (auto &t : tone) t.on = false; std::fill(std::begin(waits), std::end(waits), false); std::fill(std::begin(isDown), std::end(isDown), false); }
/* one line that is bound: the last key wins, letting it go returns to the one still held */
void TrauerklossProcessor::press(int n, float v, int ch) { lift(-1 - n); if (nheld == 32) { for (int i = 1; i < 32; i++) held[i - 1] = held[i]; nheld--; } held[nheld++] = { n, v, ch }; }
void TrauerklossProcessor::lift(int code) { const int n = code < 0 ? -1 - code : code; int k = 0; for (int i = 0; i < nheld; i++) if (held[i].note != n) held[k++] = held[i]; nheld = k; }
/* SCALE: the key becomes a tone of the scale here, once, when it goes down; what already sounds keeps its tone */
void TrauerklossProcessor::play(int n, float v, int ch)
{
    if (tuning.skips(n)) return;
    const auto t = maqam::map(n, value(SCALE) > .5f ? (value(WHITE) > .5f ? maqam::WHITE : maqam::SNAP) : maqam::OFF, juce::roundToInt(value(MAQAM)), juce::roundToInt(value(ROOT))); tone[n] = t; if (!t.on) return;
    press(n, v, ch); soloNote = n; solo.noteOn(t.key, v, dudukOf(t.key), ch, t.cents);
}
void TrauerklossProcessor::stop(int n)
{
    if (!tone[n].on) return;
    tone[n].on = false;
    lift(n); if (n != soloNote) return;
    if (nheld > 0) { const auto h = held[nheld - 1]; soloNote = h.note; const auto &t = tone[h.note]; if (t.key != tone[n].key || std::abs(t.cents - tone[n].cents) > 1) solo.noteOn(t.key, h.vel, dudukOf(t.key), h.ch, t.cents); } else { solo.noteOff(tone[n].key); soloNote = -1; }
}
void TrauerklossProcessor::handle(const juce::MidiMessage &m)
{
    const int ch = juce::jlimit(1, 16, m.getChannel()); const bool own = value(MPE) > .5f && ch > 1;
    if (m.isNoteOn()) { const int n = m.getNoteNumber(); isDown[n] = true; waits[n] = false; play(n, m.getFloatVelocity(), ch); }
    else if (m.isNoteOff()) { const int n = m.getNoteNumber(); isDown[n] = false; if (pedal) waits[n] = true; else stop(n); }
    else if (m.isPitchWheel()) { const float x = (float)(m.getPitchWheelValue() - 8192) / 8192.f; if (own) solo.bend[ch] = 48 * x; else solo.bendAll = 2 * x; }
    else if (m.isChannelPressure()) { const float x = (float)m.getChannelPressureValue() / 127.f; if (own) solo.press[ch] = x; else press1 = x; }
    else if (m.isAftertouch()) press1 = (float)m.getAfterTouchValue() / 127.f;
    else if (m.isAllNotesOff() || m.isAllSoundOff()) silence();
    else if (m.isController()) { const float x = (float)m.getControllerValue() / 127.f; switch (m.getControllerNumber()) {
        case 1: wheel = x; break; case 2: cc2 = .05f + 1.05f * x; break; case 11: cc11 = x; break;
        case 121:   /* all controllers back: the pedal is up */
        case 64: pedal = m.getControllerNumber() == 64 && x >= .5f; if (!pedal) for (int n = 0; n < 128; n++) if (waits[n]) { waits[n] = false; if (!isDown[n]) stop(n); } break; default: break; } }
}
void TrauerklossProcessor::render(float *l, float *r, int n)
{
    float a[2][32];
    while (n > 0) {
        if (untilControls <= 0) { controls(); untilControls = 32; }
        const int k = juce::jmin(n, untilControls); solo.render(a[0], a[1], k); if (damLevel > 0 || damKey >= 0) { float d[2][32]; dam.render(d[0], d[1], k); const float g = .85f * damLevel; for (int i = 0; i < k; i++) { a[0][i] += g * .80f * d[0][i]; a[1][i] += g * 1.10f * d[1][i]; } } const float to = juce::Decibels::decibelsToGain(value(VOL), -30.0f);
        const float up = 1 - std::exp(-1.f / (.0004f * (float)getSampleRate())), down = 1 - std::exp(-1.f / (.35f * (float)getSampleRate()));
        for (int i = 0; i < k; i++) {
            vol += (to - vol) * .002f; const float x = vol * a[0][i], y = vol * a[1][i];
            /* a loud tone is eased down, slowly back; the bend at the top is only the last net */
            const float pk = juce::jmax(std::abs(x), std::abs(y)), want = pk > .74f ? .74f / pk : 1.f; ease += (want - ease) * (want < ease ? up : down);
            auto safe = [](float v) { return v > .9f ? .9f + .07f * std::tanh((v - .9f) / .07f) : v < -.9f ? -.9f + .07f * std::tanh((v + .9f) / .07f) : v; };
            l[i] = safe(x * ease); r[i] = safe(y * ease); if (!std::isfinite(l[i]) || !std::isfinite(r[i])) { l[i] = r[i] = 0; ease = 1; } }
        l += k; r += k; n -= k; untilControls -= k; }
}
void TrauerklossProcessor::processBlock(juce::AudioBuffer<float> &buf, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals nd; tuning.update(); solo.tuned = tuning.semis; const int n = buf.getNumSamples(); if (L.empty()) return; ++blocks;
    auto out = [&](int from, int to) { while (from < to) { const int c = juce::jmin(to - from, (int)L.size()); render(L.data(), R.data(), c);
        if (buf.getNumChannels() >= 2) { buf.copyFrom(0, from, L.data(), c); buf.copyFrom(1, from, R.data(), c); } else if (buf.getNumChannels() == 1) for (int i = 0; i < c; i++) buf.setSample(0, from + i, .5f * (L[(size_t)i] + R[(size_t)i]));
        from += c; } };
    choose(); int pos = 0;
    for (const auto meta : midi) { const int at = juce::jlimit(0, n, meta.samplePosition); if (at > pos) { out(pos, at); pos = at; } if (meta.numBytes > 3) continue; /* (SysEx: nothing here, and copying it would need memory) */ const auto m = meta.getMessage(); const bool blew = breathe(m); if (!midiLearn.handle(m, *this, value(MPE) > .5f && m.getChannel() > 1) && !blew) handle(m); }
    if (pos < n) out(pos, n);
    for (int ch = 2; ch < buf.getNumChannels(); ch++) buf.clear(ch, 0, n);
    float e[3] {}, tremble = 0; uint32_t t = 0, newest = 0; auto bit = [](float hz) { return 1u << (((juce::roundToInt(24 * std::log2(hz / 261.6256f)) % 24) + 24) % 24); };
    for (auto &q : solo.v) if (q.on) { e[q.in] = juce::jmax(e[q.in], juce::jlimit(0.f, 1.f, q.env * q.curDyn)); if (q.gate) { t |= bit(q.f); if (q.age >= newest) { newest = q.age; instShown = q.in; tremble = q.vin * std::sin(6.2832f * q.vph); if (q.sobs != eventBefore) { eventBefore = q.sobs; ++sobs; } } } }
    bool d = false; if (damLevel > .01f) for (auto &q : dam.v) if (q.on && q.gate) { t |= bit(q.f); d = true; }
    tones = t; vibShown = tremble; damShown = d; for (int i = 0; i < 3; i++) breathShown[i] = e[i];
}
void TrauerklossProcessor::setCurrentProgram(int i)
{
    if (i < 0 || i >= getNumPrograms()) return;
    program = i; setUserName({}); float v[NPARAM]; bool named[NPARAM] {}; for (int p = 0; p < NPARAM; p++) v[p] = DEF[p].def; for (auto &s : presets()[(size_t)i].set) { v[s.p] = s.v; named[s.p] = true; }
    for (int p = 0; p < NPARAM; p++) if (ofTheSound(p) || named[p]) params[p]->setValueNotifyingHost(params[p]->convertTo0to1(v[p]));
}
void TrauerklossProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto st = apvts.copyState(); st.setProperty("uiScale", uiScale, nullptr); st.setProperty("program", program.load(), nullptr); st.setProperty("user", userName(), nullptr); st.setProperty("breath", by.load(), nullptr); midiLearn.save(st, *this); tuning.save(st);
    if (auto x = st.createXml()) copyXmlToBinary(*x, dest);
}
void TrauerklossProcessor::setStateInformation(const void *data, int size)
{
    if (auto x = getXmlFromBinary(data, size)) if (x->hasTagName(apvts.state.getType())) { auto t = juce::ValueTree::fromXml(*x); uiScale = (double)t.getProperty("uiScale", 0.0); program = juce::jlimit(0, getNumPrograms() - 1, (int)t.getProperty("program", 0)); setUserName(t.getProperty("user", "").toString()); setBreath((int)t.getProperty("breath", BREATH_AUTO)); midiLearn.load(t, *this); tuning.load(t);
        apvts.replaceState(t); }
}
juce::AudioProcessorEditor *TrauerklossProcessor::createEditor() { return new TrauerklossEditor(*this); }
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new TrauerklossProcessor(); }
