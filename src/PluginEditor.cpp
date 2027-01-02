/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (TRAUERKLOSS) */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "WindowSize.h"
#include "UserPresets.h"
#include "TipsText.h"
#include "ManualText.h"
#include "Keys.h"
using namespace tk_ui; using namespace tkp; using juce::Colour;

/* the layout is that of tools/design/tears.py and tears_assets.py */
namespace {
const Colour ICE(0xff57bfec), INK(0xffc9f1ff), PEARL(0xffb4bfc4), NIGHT(0xff080b0f);      /* one light for everything that shines: water with light in it; what is written is mother of pearl */
constexpr int rowK[12] = { REED, WOOD, AIR, WARM, LIFE, SLIDE, VIB, RATE, DAM, ROOM, SIZE, VOL };
const juce::Rectangle<int> DISPLAY(1160, 15, 306, 38), PREV(1162, 15, 44, 38), NEXT(1360, 15, 44, 38), SAVE(1398, 15, 62, 38), NAME(1206, 16, 160, 38);
constexpr float DX = DISC[0], DY = DISC[1], RDROP = DISC[2], RNAME = 148, RGLASS = 96, SQUASH = .974f, BEAD_X[4] = { 735, 831, 983, 1076 }, BEAD_Y = 34, KSTRIP = 728;
/* a picture made for the screen's pixels, put exactly on them (while the window is being resized it only stretches) */
void exact(juce::Graphics &g, const juce::Image &im, juce::Point<float> at, float size, float opacity)
{
    const float s = g.getInternalContext().getPhysicalPixelScaleFactor(); g.setOpacity(opacity);
    if (std::abs((float)im.getWidth() - size * s) < 1.0f) g.drawImageTransformed(im, juce::AffineTransform::scale(1.0f / s).translated(at));
    else g.drawImageTransformed(im, juce::AffineTransform::scale(size / (float)im.getWidth()).translated(at));
}
const auto SMOOTH =
#if JUCE_LINUX
    juce::Graphics::lowResamplingQuality;      /* (no graphics card at work there: every pixel is counted) */
#else
    juce::Graphics::mediumResamplingQuality;
#endif
}

Control::Control(Panel &p, int i, int pr) : param(pr), panel(p), index(i), shade(0.93f + 0.10f * (float)((pr * 37 + 11) % 26) / 25.0f) { setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setTitle(DEF[pr].name); }
bool Control::hitTest(int x, int y) { return juce::Point<float>((float)x, (float)y).getDistanceFrom({ SIDE * .5f, SIDE * .5f }) < 52.0f * KNOB_F; }
/* Every cap is rendered in its own place, with the light it has there, in 20 steps over 45 degrees: its ornament comes round eight times, so that is every place it can have. It turns, the light stands still.
 * The tear of crystal has 37 pictures of its own. Between two pictures one melts into the other. What came from use (dark places, hairlines) turns along, each knob has its own. The water in the groove shines as far as the value goes. */
void Control::make(float v)
{
    drawn = v; const int n = madeFor = panel.knobSize; const auto &S = panel.knobs, &T = panel.turns; const auto &P = panel.pointer; if (n < 4 || S.w < 4 || T.w < 4 || P.w < 4) return;
    /* (all distances from the middle are those of a cap of full size; KNOB_F: how large it is on the panel) */
    constexpr float CELL = 84, HALF = SIDE * .5f / KNOB_F, LINE = 42.8f; const float u = (float)SIDE / KNOB_F / (float)n, sx = (float)S.w / 1500, sy = (float)S.h / 88, tx = (float)T.w / (12 * CELL), ty = (float)T.h / (20 * CELL), px = (float)P.w / (37 * CELL), py = (float)P.h / CELL;
    const float turn = juce::degreesToRadians(v * 270.0f - 135.0f), cs = std::cos(turn), sn = std::sin(turn), step = std::fmod(v * 270.0f, 45.0f) / 2.25f, way = v * 36; const int t0 = juce::jlimit(0, 19, (int)step), t1 = (t0 + 1) % 20, p0 = juce::jlimit(0, 35, (int)way); const float tf = juce::jlimit(0.0f, 1.0f, step - (float)t0), pf = way - (float)p0;
    const float ra = juce::degreesToRadians(pf * 7.5f), rb = juce::degreesToRadians((pf - 1) * 7.5f), ca = std::cos(ra), sa = std::sin(ra), cb = std::cos(rb), sb = std::sin(rb), ax = AXIS_X[index] - KNOB_X[index], ay = AXIS_Y - KNOB_Y;
    struct Hair { float x, y, c, s, l, a; } hair[6]; juce::Random r(param * 7919 + 13); for (auto &h : hair) { const float q = 34 * std::sqrt(r.nextFloat()), a = r.nextFloat() * 6.28f, w = r.nextFloat() * 6.28f; h = { q * std::cos(a), q * std::sin(a), std::cos(w), std::sin(w), 4 + 11 * r.nextFloat(), (r.nextInt(3) ? .16f : -.22f) * (.4f + .6f * r.nextFloat()) }; }
    const float w1 = r.nextFloat() * 6.28f, w2 = r.nextFloat() * 6.28f, w3 = r.nextFloat() * 6.28f, age = .10f + .16f * r.nextFloat();
    auto b = pics::blank(n, n), e = pics::blank(n, n);
    auto tap = [](const auto &im, int ch, float x, float y, float *o) { x = juce::jlimit(0.0f, (float)im.w - 1.01f, x); y = juce::jlimit(0.0f, (float)im.h - 1.01f, y); const int i = (int)x, j = (int)y; const float p = x - (float)i, q = y - (float)j; const uint8_t *a = &im.p[(size_t)((j * im.w + i) * ch)], *c = a + im.w * ch; for (int z = 0; z < ch; z++) o[z] = ((float)a[z] * (1 - p) + (float)a[z + ch] * p) * (1 - q) + ((float)c[z] * (1 - p) + (float)c[z + ch] * p) * q; };
    auto stone = [&](float dx, float dy, float *o) {      /* the tear at this place (from the middle of the knob), two pictures of it, each turned the little that is missing */
        dx = dx * KNOB_F - ax; dy = dy * KNOB_F - ay; float a[4], c[4]; auto at = [&](int f, float x, float y, float *z) { tap(P, 4, ((float)f * CELL + juce::jlimit(1.0f, CELL - 1, CELL * .5f + x)) * px - .5f, (CELL * .5f + y) * py - .5f, z); };
        at(p0, dx * ca + dy * sa, dy * ca - dx * sa, a); at(p0 + 1, dx * cb + dy * sb, dy * cb - dx * sb, c); for (int z = 0; z < 4; z++) o[z] = a[z] + (c[z] - a[z]) * pf; };
    {
        const juce::Image::BitmapData bd(b, juce::Image::BitmapData::writeOnly), ed(e, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
            const float dx = ((float)x + .5f) * u - HALF, dy = ((float)y + .5f) * u - HALF, d = std::sqrt(dx * dx + dy * dy);
            if (d < 47) { float k[3], s[4] {}, sh[4] {}; tap(S, 3, (KNOB_X[index] + dx * KNOB_F) * sx - .5f, (KNOB_Y - KSTRIP + dy * KNOB_F) * sy - .5f, k);
                if (d < 42.4f) {
                    float a[3], c[3]; const float gx = ((float)index * CELL + CELL * .5f + dx * KNOB_F) * tx - .5f, gy = CELL * .5f + dy * KNOB_F, cap = 1 - wet::sm(41.0f, 42.4f, d); tap(T, 3, gx, ((float)t0 * CELL + gy) * ty - .5f, a); tap(T, 3, gx, ((float)t1 * CELL + gy) * ty - .5f, c);
                    const float qx = dx * cs + dy * sn, qy = dy * cs - dx * sn, dirt = .5f + .5f * std::sin(qx * .115f + w1 + 1.7f * std::sin(qy * .083f + w2)) * std::sin(qy * .127f + w3); float m = shade * (1.03f - age * dirt * dirt * 1.6f); for (auto &h : hair) { const float zx = qx - h.x, zy = qy - h.y, l = zx * h.c + zy * h.s, w = zy * h.c - zx * h.s; if (l > 0 && l < h.l) m += h.a * std::exp(-w * w * 9) * (1 - l / h.l); }
                    for (int z = 0; z < 3; z++) k[z] += ((a[z] + (c[z] - a[z]) * tf) * m - k[z]) * cap;
                    stone(dx, dy, s); stone(dx - 1.3f, dy - 1.7f, sh); }
                const float a = 1 - wet::sm(44.5f, 47, d), over = 1 - s[3] / 255, dark = 1 - .55f * sh[3] / 255; int o[3]; for (int z = 0; z < 3; z++) o[z] = juce::jlimit(0, 255, juce::roundToInt(a * (k[z] * dark * over + s[z])));
                const int a8 = juce::roundToInt(255 * a); ((juce::PixelARGB *)bd.getPixelPointer(x, y))->setARGB((uint8_t)a8, (uint8_t)juce::jmin(a8, o[0]), (uint8_t)juce::jmin(a8, o[1]), (uint8_t)juce::jmin(a8, o[2])); }
            if (d > 36 && d < 54.5f) {
                const float at = (std::atan2(dx, -dy) * 57.29578f + 135) / 270, on = wet::sm(-.010f, .010f, v - at) * wet::sm(-.022f, .010f, at) * (v > .003f ? 1.0f : 0.0f), q = (d - LINE) / 1.45f, line = std::exp(-q * q), gap = .12f + .88f * wet::sm(39.0f, 41.2f, d), soft = std::exp(-std::abs(d - LINE) / 1.5f), far_ = std::exp(-std::abs(d - LINE) / 4.5f) * (1 - wet::sm(46, 54, d));
                const float end = (v - at) * 270 * .0174533f * LINE, tip = std::exp(-(end * end / 9 + (d - LINE) * (d - LINE) / 5.0f)) * (v > .003f ? 1.0f : 0.0f), alive = .80f + .20f * std::sin(dx * .21f + std::sin(dy * .17f) * 2.1f) * std::sin(dy * .19f + 1.3f + (float)index);
                const float h = gap * (on * (.72f * line * alive + .20f * soft + .07f * far_) + .55f * tip), w = gap * (on * .24f * line * alive + .25f * tip); if (h + w < .003f) continue;
                const int R = (int)(255 * wet::tone(.204f * h + .75f * w)), g = (int)(255 * wet::tone(.93f * h + .95f * w)), bl = (int)(255 * wet::tone(1.51f * h + w)), A = juce::jmax(R, g, bl); ((juce::PixelARGB *)ed.getPixelPointer(x, y))->setARGB((uint8_t)A, (uint8_t)R, (uint8_t)g, (uint8_t)bl); }
        }
    }
    body = pics::finished(b); ember = pics::finished(e);
}
void Control::paint(juce::Graphics &g)
{
    auto *pr = panel.proc.param(param); const float n = pr->getValue(); if (std::abs(n - drawn) > 1e-5f || madeFor != panel.knobSize) make(n);
    if (body.isValid()) { exact(g, body, {}, SIDE, 1); exact(g, ember, {}, SIDE, isMouseOverOrDragging() ? 1.0f : .92f); }
    if (panel.proc.midiLearn.isLearning(pr->getParameterIndex())) { g.setColour(INK); g.drawEllipse(juce::Rectangle<float>(106 * KNOB_F, 106 * KNOB_F).withCentre({ SIDE * .5f, SIDE * .5f }), 2.5f); }
}
void Control::mouseEnter(const juce::MouseEvent &) { panel.show(param); repaint(); }
void Control::mouseExit(const juce::MouseEvent &) { if (!open) panel.show(-1); repaint(); }
void Control::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param);
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    if (e.mods.isCommandDown()) return;      /* (typing a value: swtd::ValueEntry) */
    start = p->getValue(); open = true; grip.take(p); panel.show(param);
}
void Control::mouseDrag(const juce::MouseEvent &e)
{
    if (!open) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, start - (float)e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1100.0f : 240.0f));
    if (std::abs(v - p->getValue()) > 1e-6f) p->setValueNotifyingHost(v);
}
void Control::mouseUp(const juce::MouseEvent &) { if (!open) return; open = false; grip.letGo(); if (!isMouseOver()) panel.show(-1); }
void Control::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    auto *p = panel.proc.param(param); swtd::gestureTouch(this, p); p->setValueNotifyingHost(p->getDefaultValue()); start = p->getValue();
}
void Control::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    const int s = swtd::wheelSteps(this, w); if (s == 0) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, p->getValue() + (float)s * 0.02f); if (std::abs(v - p->getValue()) < 1e-6f) return;
    swtd::gestureTouch(this, p); p->setValueNotifyingHost(v);
}

Bead::Bead(Panel &p, int pr, juce::Rectangle<int> area) : param(pr), panel(p) { setBounds(area); setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(shownAs(pr, 1)); }
bool Bead::on() const { return panel.proc.value(param) > .5f; }
void Bead::paint(juce::Graphics &g)
{
    const auto c = juce::Point<float>(15, (float)getHeight() * .5f); if (isMouseOver()) { g.setColour(ICE.withAlpha(.55f)); g.drawEllipse(c.x - 11.5f, c.y - 11.5f, 23, 23, 1.2f); }
    if (panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) { g.setColour(INK); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2), 6, 2); }
}
void Bead::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param); if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    swtd::gestureTouch(this, p); p->setValueNotifyingHost(on() ? 0.0f : 1.0f); panel.say(juce::String(DEF[param].name) + "   " + shownAs(param, panel.proc.value(param)));
}

/* ---- the night. There are two pictures: every drop dark, and every drop alight. Each light is cut out of the second one and laid over the first, as strong as it shines. */
void Night::fit(const pics::Rgb &a, const pics::Rgb &b, double scale)
{
    const float s = (float)a.w / 1500.0f; std::vector<juce::Image> made((size_t)LAMPS);
    pics::each(LAMPS, [&](int l) {
        const bool sw = l >= BEADS; const auto r = juce::Rectangle<float>(112, sw ? 60.f : 112.f).withCentre({ sw ? BEAD_X[l - BEADS] : DROP_X[l], sw ? BEAD_Y : DROP_Y[l] });
        const auto q = r.transformedBy(juce::AffineTransform::scale(s)).getSmallestIntegerContainer().getIntersection({ 0, 0, a.w, a.h }); auto im = pics::blank(q.getWidth(), q.getHeight()); lamp[l].box = q.toFloat() / s; const juce::Image::BitmapData o(im, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < q.getHeight(); y++) for (int x = 0; x < q.getWidth(); x++) {
            const size_t i = (size_t)(((y + q.getY()) * a.w + x + q.getX()) * 3); const uint8_t *A = &a.p[i], *B = &b.p[i]; const int most = juce::jmax(B[0] - A[0], B[1] - A[1], B[2] - A[2]); if (most < 3) continue; float w = 1;
            if (!sw) { const float X = ((float)(x + q.getX()) + .5f) / s - DX, Y = ((float)(y + q.getY()) + .5f) / s - DY; float turn = std::atan2(X, -Y / SQUASH) / juce::MathConstants<float>::twoPi * 24 - (float)l; turn -= 24 * std::round(turn / 24); w = 1 - wet::sm(0, 1, std::abs(turn)); }      /* two neighbours share the light between them */
            else { const float X = ((float)(x + q.getX()) + .5f) / s - BEAD_X[l - BEADS]; w = 1 - wet::sm(38, 56, std::abs(X)); }
            const float on = wet::sm(2, 26, (float)most) * w; const int A8 = juce::jlimit(0, 255, juce::roundToInt(255 * on)); ((juce::PixelARGB *)o.getPixelPointer(x, y))->setARGB((uint8_t)A8, (uint8_t)juce::jmin(A8, (int)((float)B[0] * on)), (uint8_t)juce::jmin(A8, (int)((float)B[1] * on)), (uint8_t)juce::jmin(A8, (int)((float)B[2] * on))); }
        made[(size_t)l] = im; });
    for (int i = 0; i < LAMPS; i++) lamp[i].light = pics::finished(made[(size_t)i]);
    /* the bridle in its five places */
    const auto all = pics::load("bridle_png"); const int fw = all.getWidth() / 5, fh = all.getHeight(), w = juce::jmax(1, juce::roundToInt(BRIDLE_W * scale)), h = juce::jmax(1, juce::roundToInt(BRIDLE_H * scale)); const juce::Image::BitmapData in(all, juce::Image::BitmapData::readOnly);
    for (int k = 0; k < 5; k++) { std::vector<uint8_t> raw((size_t)(fw * fh * 4)), out((size_t)(w * h * 4)); for (int y = 0; y < fh; y++) for (int x = 0; x < fw; x++) { const auto c = in.getPixelColour(k * fw + x, y).getPixelARGB(); uint8_t *o = &raw[(size_t)((y * fw + x) * 4)]; o[0] = c.getRed(); o[1] = c.getGreen(); o[2] = c.getBlue(); o[3] = c.getAlpha(); }
        pics::scale(raw.data(), fw, fh, fw * 4, out.data(), w, h, 4); auto im = pics::blank(w, h); { const juce::Image::BitmapData o(im, juce::Image::BitmapData::writeOnly); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const uint8_t *c = &out[(size_t)((y * w + x) * 4)]; ((juce::PixelARGB *)o.getPixelPointer(x, y))->setARGB(c[3], juce::jmin(c[0], c[3]), juce::jmin(c[1], c[3]), juce::jmin(c[2], c[3])); } } ring[k] = pics::finished(im); }
}
void Night::Lamp::draw(juce::Graphics &g, float v) const { if (v >= .004f && light.isValid()) exact(g, light, box.getPosition(), box.getWidth(), juce::jmin(1.0f, v)); }
/* the reed: from the cord to the lips, wider and wider */
int Night::who(juce::Point<int> p)
{
    const float x = (float)p.x, y = (float)p.y; if (x < 150 || x > 934) return -1; const float up = juce::jmap(x, 150.f, 934.f, 0.f, 1.f), top = 243 - 66 * wet::sm(.12f, .95f, up), low = 414 + 26 * wet::sm(.10f, .75f, up); if (y < top || y > low) return -1;
    return x < 440 ? 0 : x < 612 ? 1 : 2;
}
Night::Place Night::onDisc(juce::Point<int> p, int *root)
{
    const float x = (float)p.x - DX, y = (float)p.y - DY, r = std::hypot(x, y); if (r < RGLASS) return GLASS; if (r > 236) return NOWHERE;
    if (root != nullptr) *root = (juce::roundToInt(std::atan2(x, -y) / juce::MathConstants<float>::twoPi * 12) + 12) % 12;
    return RING;
}
void Night::set(int pr, int v) { auto *p = panel.proc.param(pr); const float to = p->convertTo0to1((float)v); if (std::abs(to - p->getValue()) > 1e-6f) { swtd::gestureTouch(this, p); p->setValueNotifyingHost(to); } panel.say(juce::String(DEF[pr].name) + "   " + shownAs(pr, (float)v)); }
void Night::mouseMove(const juce::MouseEvent &e)
{
    int root = 0; const auto at = onDisc(e.getPosition(), &root); const int h = at == NOWHERE ? who(e.getPosition()) : at == GLASS ? 100 : 200 + root; if (h == hover) return;
    hover = h; setMouseCursor(h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    if (h >= 200) panel.say(juce::String("ROOT   ") + noteName(root), 900); else if (h == 100) panel.say("MAQAM   " + shownAs(MAQAM, panel.proc.value(MAQAM)), 900); else if (h >= 0) panel.say(instName(h), 900);
}
void Night::mouseExit(const juce::MouseEvent &) { hover = -1; }
void Night::menu()
{
    juce::PopupMenu m; const int now = juce::roundToInt(panel.proc.value(MAQAM)); for (int i = 0; i < maqam::NSCALES; i++) m.addItem(1 + i, maqam::SCALES[i].name, true, i == now);
    juce::Component::SafePointer<Night> me(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(juce::Rectangle<int>(120, 60).withCentre({ (int)DX, (int)DY }))), [me](int r) { if (me != nullptr && r > 0) me->set(MAQAM, r - 1); });
}
void Night::mouseDown(const juce::MouseEvent &e)
{
    int root = 0; const auto at = onDisc(e.getPosition(), &root);
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(at == GLASS ? MAQAM : at == RING ? ROOT : INST)); return; }
    if (at == GLASS) menu(); else if (at == RING) set(ROOT, root); else if (const int i = who(e.getPosition()); i >= 0) panel.choose(i);
}
void Night::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &w)
{
    const auto at = onDisc(e.getPosition()); if (at == NOWHERE) return; const int s = swtd::wheelSteps(this, w); if (s == 0) return;
    const int pr = at == GLASS ? MAQAM : ROOT, n = pr == MAQAM ? maqam::NSCALES : 12; set(pr, ((juce::roundToInt(panel.proc.value(pr)) + (s > 0 ? 1 : -1)) % n + n) % n);
}
void Night::light(int i, float to, float dt, float up, float down)
{
    auto &l = lamp[i]; l.v += (to - l.v) * juce::jmin(1.0f, dt * (to > l.v ? up : down)); if (std::abs(l.v - to) < 0.004f) l.v = to;
    if (std::abs(l.v - l.shown) > 0.008f || (l.v == to && l.shown != to)) { l.shown = l.v; repaint(l.box.getSmallestIntegerContainer().expanded(1)); if (i >= BEADS) panel.repaint(l.box.getSmallestIntegerContainer().expanded(1)); }
}
/* between two of its five places the nearer picture is moved along and made as high as the reed is there */
juce::Rectangle<float> Night::bridleBox(float at) const
{
    const int k = juce::jlimit(0, 4, juce::roundToInt(at)), n = juce::jlimit(0, 4, at > (float)k ? k + 1 : k - 1); const float f = std::abs(at - (float)k); auto mid = [&](int i) { return BRIDLE[k][i] + (BRIDLE[n][i] - BRIDLE[k][i]) * f; };
    const float grow = (mid(3) - mid(2)) / (BRIDLE[k][3] - BRIDLE[k][2]); return { BRIDLE[k][0] + mid(4) - BRIDLE[k][4], mid(2) - (BRIDLE[k][2] - BRIDLE[k][1]) * grow, BRIDLE_W, BRIDLE_H * grow };
}
void Night::step(float dt)
{
    const bool all = panel.proc.value(SPLIT) > .5f; const float to = 2.0f * (float)(all ? panel.proc.playing() : juce::roundToInt(panel.proc.value(INST)));      /* SPLIT: it goes where the player goes */
    bridle = bridle < 0 ? to : bridle + (to - bridle) * (1 - std::exp(-dt * 11)); if (std::abs(bridle - to) < .004f) bridle = to;
    if (std::abs(bridle - bridleShown) > .003f) { repaint(bridleBox(juce::jmax(0.f, bridleShown)).getUnion(bridleBox(bridle)).getSmallestIntegerContainer().expanded(2)); bridleShown = bridle; }
    const auto &sc = maqam::SCALES[juce::roundToInt(panel.proc.value(MAQAM))]; const int root = juce::roundToInt(panel.proc.value(ROOT)); const bool on = panel.proc.value(SCALE) > .5f; const uint32_t now = panel.quiet < .6f ? panel.proc.sounding() : 0; uint32_t in = 0;
    for (float c : sc.c) in |= 1u << (((juce::roundToInt(((float)root * 100 + sc.root + c) / 50)) % 24 + 24) % 24);
    for (int i = 0; i < 24; i++) light(i, (now >> i & 1) ? 1.0f : (in >> i & 1) ? (on ? (i == 2 * root ? 0.62f : 0.36f) : 0.10f) : 0.0f, dt, 22, 6);
    for (int i = 0; i < 4; i++) light(BEADS + i, panel.beads[i]->on() ? 0.92f : 0.0f, dt, 16, 16);
    const int d = root + 16 * juce::roundToInt(panel.proc.value(MAQAM)) + (on ? 4096 : 0) + (panel.proc.value(WHITE) > .5f ? 8192 : 0); if (d != seenDisc) { seenDisc = d; repaint(juce::Rectangle<float>(350, 340).withCentre({ DX, DY }).getSmallestIntegerContainer()); }
}
void Night::paint(juce::Graphics &g)
{
    const auto clip = g.getClipBounds(); g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality);
    if (bridle >= 0) { const auto q = bridleBox(bridle); if (const auto &im = ring[juce::jlimit(0, 4, juce::roundToInt(bridle))]; im.isValid() && clip.toFloat().intersects(q)) { if (std::abs(bridle - std::round(bridle)) < 1e-4f) exact(g, im, q.getPosition(), q.getWidth(), 1); else { g.setOpacity(1); g.drawImage(im, q); } } }
    for (int i = 0; i < BEADS; i++) if (auto &l = lamp[i]; l.shown > 0.004f && clip.toFloat().intersects(l.box)) l.draw(g, l.shown);
    if (!clip.toFloat().intersects(juce::Rectangle<float>(350, 340).withCentre({ DX, DY }))) return;
    const auto &sc = maqam::SCALES[juce::roundToInt(panel.proc.value(MAQAM))]; const int root = juce::roundToInt(panel.proc.value(ROOT)); const bool on = panel.proc.value(SCALE) > .5f; const float ink = on ? 1.0f : 0.45f; bool in[12] {}; for (float c : sc.c) { const float at = std::fmod((float)root * 100 + sc.root + c + 2400, 1200.f); const int n = juce::roundToInt(at / 100); in[n % 12] = true; if (const float off = at - 100.f * (float)n; std::abs(off) > 25) in[(n + (off > 0 ? 1 : 11)) % 12] = true; }
    /* the names of the tones lie under the water: those of the scale clear, the others faint. A quarter tone lies between two of them */
    g.setFont(panel.font(27)); for (int i = 0; i < 12; i++) { const float a = (float)i * juce::MathConstants<float>::twoPi / 12; const auto r = juce::Rectangle<float>(52, 30).withCentre({ DX + RNAME * std::sin(a), DY - RNAME * SQUASH * std::cos(a) }); g.setColour(juce::Colours::black.withAlpha(.35f)); g.drawText(noteName(i), r.translated(.9f, 1.1f), juce::Justification::centred, false); g.setColour(on && in[i] ? Colour(0xffd3e6ee) : Colour(0xff93a2ab).withAlpha(.62f)); g.drawText(noteName(i), r, juce::Justification::centred, false); }
    auto put = [&](const juce::String &t, float y, float h, float level, float k) { panel.hotText(g, t, juce::Rectangle<float>(196, 60).withCentre({ DX, y }), h, k, level); };
    put(sc.name, DY - 9, 50, ink, 0.05f); put(on ? "ON " + juce::String(noteName(root)) : "SCALE OFF", DY + 27, 23, on ? 0.92f : 0.62f, 0.10f); if (on && panel.proc.value(WHITE) > .5f) put("WHITE KEYS", DY + 52, 17, 0.75f, 0.06f);
}

/* ---- the water */
Rain::Rain(Panel &p) : juce::Thread("TRAUERKLOSS water"), panel(p) {}
Rain::~Rain() { signalThreadShouldExit(); notify(); stopThread(3000); }
void Rain::load()
{
    w.plate = pics::sized("panel_jpg", wet::Water::W, wet::Water::H).p; if (threadShouldExit()) return; w.dry = pics::unpack(pics::load("dry_jpg")).p; if (threadShouldExit()) return;
    w.gold = 54 * KNOB_F; w.start(KNOB_X, 12, DX, DY, RDROP); int i = 0; for (auto *l : { &w.kloss, &w.rain, &w.roll }) { pic[i].at = { l->x, l->y, l->w, l->h }; pic[i++].soft = pics::blank(l->w, l->h); }
}
void Rain::work()
{
    const double a = juce::Time::getMillisecondCounterHiRes(); w.step(juce::jlimit(0.0f, 0.1f, due), to, vib, sob, ended); w.paint(); sob = ended = false; int i = 0;
    for (auto *l : { &w.kloss, &w.rain, &w.roll }) { auto &q = pic[i++]; if (l->fresh) { const juce::Image::BitmapData b(q.soft, juce::Image::BitmapData::writeOnly); for (int y = 0; y < l->h; y++) std::memcpy(b.getLinePointer(y), &l->p[(size_t)(y * l->w)], (size_t)l->w * 4); q.fresh = true; q.empty = l->empty; l->fresh = false; } }
    cost += juce::Time::getMillisecondCounterHiRes() - a; ++frames;
}
void Rain::run()
{
    load(); if (threadShouldExit()) return;
    work(); state = DONE;
    while (!threadShouldExit()) { wait(-1); if (threadShouldExit()) return; if (state == ASKED) { work(); state = DONE; } }
}
void Rain::take() { for (auto &q : pic) if (q.fresh) { q.im = q.empty ? juce::Image() : pics::finished(q.soft); q.fresh = false; panel.repaint(q.at); } moving = w.busy(); any = true; }
/* breath is water. When nobody plays any more the last drops run out, then everything stands still and nothing is worked out, until somebody plays again. */
void Rain::tick(float dt, float breath, bool looked)
{
    due += dt; if (breath > .02f) { calm = 5; line = true; over = 0; } else { calm = juce::jmax(looked ? .3f : 0.0f, calm - dt); if (line && (over += dt) > .22f) { line = false; ended = true; } }
    const int n = panel.proc.sobbed(); if (n != sobsSeen) { sobsSeen = n; sob = true; } if (any && born < 1) { born = juce::jmin(1.0f, born + dt * 3); for (auto &q : pic) panel.repaint(q.at); }
    if (still) { if (state == NOTYET) { load(); state = FREE; } to = breath; vib = panel.proc.trembling(); work(); due = 0; take(); born = 1; return; }
    if (!panel.isShowing() && !unseen) return;
    if (state == NOTYET && !isThreadRunning()) { startThread(juce::Thread::Priority::low); return; }
    if (state == DONE) { take(); state = FREE; }
    if (state == FREE && due > juce::jlimit(.030f, .4f, pace) && awake()) { to = breath; vib = panel.proc.trembling(); state = ASKED; notify(); due = 0; }
}
void Rain::draw(juce::Graphics &g)
{
    g.setImageResamplingQuality(SMOOTH); for (auto &q : pic) if (q.im.isValid() && g.getClipBounds().intersects(q.at)) { g.setOpacity(born); g.drawImage(q.im, q.at.toFloat()); }
    if (g.getClipBounds().getHeight() > 300) pace += (.0025f * (float)(juce::Time::getMillisecondCounterHiRes() - began) - pace) * .2f;      /* never more than four tenths of the window's time: a slow computer gets fewer pictures */
}

Panel::Panel(TrauerklossProcessor &p) : proc(p), window(*this), breath(*this), rain(*this)
{
    setSize(W, H); setOpaque(true);
    { const auto m = pics::data("KufamName_ttf"); face = juce::Typeface::createSystemTypefaceFor(m.getData(), m.getSize()); }
    window.setBounds(0, 0, W, 606); addAndMakeVisible(window);
    breath.setBounds(W / 2 - 150, 508, 300, 46); addAndMakeVisible(breath);
    auto bead = [&](int pr, juce::Rectangle<int> r) { addAndMakeVisible(beads.add(new Bead(*this, pr, r))); }; bead(SCALE, { 720, 19, 90, 30 }); bead(WHITE, { 816, 19, 146, 30 }); bead(SPLIT, { 968, 19, 86, 30 }); bead(MPE, { 1061, 19, 74, 30 });
    for (int i = 0; i < 12; i++) { auto *c = controls.add(new Control(*this, i, rowK[i])); c->setBounds(juce::roundToInt(KNOB_X[i] - Control::SIDE * .5f), (int)KNOB_Y - Control::SIDE / 2, Control::SIDE, Control::SIDE); addAndMakeVisible(c); }
    help.withTuning(proc.tuning).withZoom().withManual(kManual, "TRAUERKLOSS"); help.setBounds(310, 20, 28, 28); addAndMakeVisible(help); kofi.setBounds(346, 20, 28, 28); addAndMakeVisible(kofi);
    entry.setBounds(NAME.reduced(2, 4)); entry.setFont(font(21)); entry.setJustification(juce::Justification::centred); entry.setInputRestrictions(24); entry.setSelectAllWhenFocused(true); entry.setTextToShowWhenEmpty("NAME", ICE.withAlpha(0.4f));
    entry.setColour(juce::TextEditor::backgroundColourId, Colour(0xff070b10)); entry.setColour(juce::TextEditor::outlineColourId, ICE.withAlpha(0.5f)); entry.setColour(juce::TextEditor::focusedOutlineColourId, ICE); entry.setColour(juce::TextEditor::textColourId, INK); entry.setColour(juce::TextEditor::highlightColourId, ICE.withAlpha(0.35f)); entry.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    entry.onReturnKey = [this] { done(true); }; entry.onEscapeKey = [this] { done(false); }; addChildComponent(entry);
    startTimerHz(60);
}
/* the instrument in its three parts: a click on the knobs' names brings them near */
std::vector<szoom::Section> Panel::sections()
{
    std::vector<szoom::Section> v; for (int q = 0; q < 12; q += 4) { const float x = KNOB_X[q] - 58, w = KNOB_X[q + 3] - KNOB_X[q] + 116; v.push_back({ { x, 672, w, 166 }, { x + 4, 688, w - 8, 24 } }); }
    return v;
}
void Panel::fit(double s)
{
    if (std::abs(s - px) < 1e-4) return;
    px = s; auto at = [s](double v) { return juce::jmax(1, juce::roundToInt(v * s)); }; pics::Rgb still, lit; const int w = at(W), h = at(H), cell = at(Control::SIDE);
    pics::each(4, [&](int i) { if (i == 0) still = pics::sized("panel_jpg", w, h); else if (i == 1) lit = pics::sized("lit_jpg", w, h); else if (i == 2) turns = pics::sized("turns_jpg", at(12 * 84), at(20 * 84)); else {
        knobs = pics::sized("knobs_jpg", w, at(88)); const auto im = pics::load("pointer_png").convertedToFormat(juce::Image::ARGB); const juce::Image::BitmapData q(im, juce::Image::BitmapData::readOnly); const int mw = im.getWidth(), mh = im.getHeight(); std::vector<uint8_t> c((size_t)(mw * mh * 4)); size_t k = 0;
        for (int y = 0; y < mh; y++) for (int x = 0; x < mw; x++) { const auto &z = *(const juce::PixelARGB *)q.getPixelPointer(x, y); c[k++] = z.getRed(); c[k++] = z.getGreen(); c[k++] = z.getBlue(); c[k++] = z.getAlpha(); }
        pointer.w = at(37 * 84); pointer.h = at(84); pointer.p.resize((size_t)(pointer.w * pointer.h * 4)); pics::scale(c.data(), mw, mh, mw * 4, pointer.p.data(), pointer.w, pointer.h, 4); } });
    knobSize = cell; window.fit(still, lit, s); back = pics::finished(pics::image(still)); for (auto *k : controls) k->drawn = -1; repaint();
}
void Panel::hotText(juce::Graphics &g, const juce::String &t, juce::Rectangle<float> r, float h, float kern, float level) const
{
    auto f = font(h, kern); const float w = juce::GlyphArrangement::getStringWidth(f, t); if (w > r.getWidth()) f = f.withHeight(juce::jmax(11.0f, h * r.getWidth() / w)); g.setFont(f);
    /* its glow: the writing twice out of focus, kept until it says something else */
    const float k = juce::jlimit(.5f, 1.5f, (float)px * .5f), rim = 16; const juce::String key = t + "/" + juce::String(f.getHeight(), 1) + "/" + juce::String(k, 2); auto *at = &glows[0]; for (auto &q : glows) { if (q.key == key) { at = &q; break; } if (q.used < at->used) at = &q; }
    if (at->key != key) {
        const int gw = juce::roundToInt((juce::jmin(w, r.getWidth()) + 2 * rim) * k), gh = juce::roundToInt((h + 2 * rim) * k); auto soft = pics::blank(gw, gh); { juce::Graphics q(soft); q.addTransform(juce::AffineTransform::scale(k)); q.setFont(f); q.setColour(juce::Colours::white); q.drawText(t, juce::Rectangle<float>(0, 0, (float)gw / k, (float)gh / k), juce::Justification::centred, false); }
        const size_t n = (size_t)(gw * gh); std::vector<float> a(n), sum(n); juce::Image::BitmapData b(soft, juce::Image::BitmapData::readWrite); for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) a[(size_t)(y * gw + x)] = (float)b.getPixelPointer(x, y)[juce::PixelARGB::indexA];
        auto blur = [&](float sigma) { std::vector<float> c((size_t)(2 * (int)(3 * sigma) + 1)), z(n); const int R = (int)c.size() / 2; float all = 0; for (int i = -R; i <= R; i++) all += c[(size_t)(i + R)] = std::exp(-.5f * (float)(i * i) / (sigma * sigma)); for (auto &v : c) v /= all;
            for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { float v = 0; for (int i = juce::jmax(-R, -x); i <= juce::jmin(R, gw - 1 - x); i++) v += c[(size_t)(i + R)] * a[(size_t)(y * gw + x + i)]; z[(size_t)(y * gw + x)] = v; }
            for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { float v = 0; for (int i = juce::jmax(-R, -y); i <= juce::jmin(R, gh - 1 - y); i++) v += c[(size_t)(i + R)] * z[(size_t)((y + i) * gw + x)]; sum[(size_t)(y * gw + x)] += v * (sigma < 3 * k ? .75f : 1.05f); } }; blur(1.7f * k); blur(5.0f * k);
        for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { const int v = (int)juce::jmin(255.0f, sum[(size_t)(y * gw + x)]); ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB((uint8_t)v, (uint8_t)(v * 30 / 255), (uint8_t)(v * 158 / 255), (uint8_t)v); }
        at->key = key; at->im = pics::finished(soft); }
    at->used = ++glowClock; g.setOpacity(level); g.drawImage(at->im, juce::Rectangle<float>((float)at->im.getWidth() / k, (float)at->im.getHeight() / k).withCentre(r.getCentre()));
    g.setColour(INK.interpolatedWith(juce::Colours::white, .30f).withAlpha(level)); g.drawText(t, r, juce::Justification::centred, false);
}
void Panel::paint(juce::Graphics &g)
{
    rain.began = juce::Time::getMillisecondCounterHiRes();
    if (back.isValid()) exact(g, back, {}, W, 1); else g.fillAll(NIGHT);
    g.setOpacity(1); rain.draw(g);
    for (int i = 0; i < 4; i++) { auto &l = window.lamp[Night::BEADS + i]; if (g.getClipBounds().toFloat().intersects(l.box)) l.draw(g, l.shown); }
    if (!g.getClipBounds().intersects(DISPLAY)) return;
    hotText(g, shown >= 0 ? juce::String(DEF[shown].name) + "   " + shownAs(shown, proc.value(shown)) : note.isNotEmpty() ? note : soundName(), NAME.toFloat().reduced(4, 0), 28, 0.04f, 1);
    auto arrow = [&](juce::Rectangle<int> b, float d) { const auto c = b.getCentre().toFloat(); juce::Path p; p.addTriangle(c.x - d * 5, c.y - 7, c.x - d * 5, c.y + 7, c.x + d * 7, c.y); g.setColour(Colour(0xff1f9fe0).withAlpha(.042f)); for (float w = 1.5f; w < 17; w += 1.5f) g.strokePath(p, juce::PathStrokeType(w, juce::PathStrokeType::curved)); g.setColour(INK); g.fillPath(p); };
    arrow(PREV, -1); arrow(NEXT, 1); hotText(g, entry.isVisible() ? "OK" : "SAVE", SAVE.toFloat().translated(0, 1), 20, 0.04f, .95f);
}
void Panel::show(int p) { shown = p; repaint(DISPLAY.expanded(2)); }
void Panel::say(const juce::String &t, double ms) { note = t; noteEnd = juce::Time::getMillisecondCounterHiRes() + ms; repaint(DISPLAY.expanded(2)); }
void Panel::choose(int i)
{
    if (auto *q = proc.param(SPLIT); q->getValue() > .5f) { swtd::gestureTouch(this, q); q->setValueNotifyingHost(0); }      /* one duduk alone */
    auto *p = proc.param(INST); swtd::gestureTouch(this, p); p->setValueNotifyingHost(p->convertTo0to1((float)i)); say(instName(i));
}
/* the row: the built-in sounds, then the player's own */
void Panel::step(int d)
{
    done(false); const auto own = userpresets::names(); const int f = proc.getNumPrograms(), n = f + own.size(); const auto u = proc.userName(); const int at = u.isNotEmpty() && own.contains(u) ? f + own.indexOf(u) : proc.program.load(), to = (at + d + n) % n;
    if (to < f) proc.setCurrentProgram(to); else userpresets::load(proc, own[to - f]);
}
void Panel::askName() { entry.setText(proc.userName(), false); entry.setVisible(true); entry.grabKeyboardFocus(); repaint(DISPLAY); }
void Panel::done(bool keep)
{
    if (!entry.isVisible()) return;
    const auto t = entry.getText(); if (keep && t.trim().isEmpty()) return;
    entry.setVisible(false); repaint(DISPLAY);
    if (keep) { note = userpresets::save(proc, t, proc.userName()).isNotEmpty() ? "SAVED" : "NOT SAVED"; noteEnd = juce::Time::getMillisecondCounterHiRes() + 1300; }
}
void Panel::menu()
{
    enum { ASK = 1, OVER, DEL, OPEN, FACTORY = 100, OWN = 1000 }; const auto u = proc.userName(); const auto own = userpresets::names(); juce::PopupMenu m;
    for (int i = 0; i < proc.getNumPrograms(); i++) m.addItem(FACTORY + i, proc.getProgramName(i), true, u.isEmpty() && i == proc.program);
    if (!own.isEmpty()) { m.addSectionHeader("YOUR SOUNDS"); for (int i = 0; i < own.size(); i++) m.addItem(OWN + i, own[i], true, own[i] == u); }
    m.addSeparator(); if (u.isNotEmpty()) m.addItem(OVER, "Save \"" + u + "\""); m.addItem(ASK, "Save as..."); if (u.isNotEmpty() && own.contains(u)) { juce::PopupMenu d; d.addItem(DEL, "Yes, delete it"); m.addSubMenu("Delete \"" + u + "\"", d); } m.addItem(OPEN, "Open the folder");
    juce::Component::SafePointer<Panel> me(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(DISPLAY)), [me, own, u](int r) {
        if (me == nullptr || r == 0) return;
        auto &p = me->proc;
        if (r >= OWN) userpresets::load(p, own[r - OWN]);
        else if (r >= FACTORY) p.setCurrentProgram(r - FACTORY);
        else if (r == ASK) me->askName();
        else if (r == OVER) { me->note = userpresets::save(p, u, u).isNotEmpty() ? "SAVED" : "NOT SAVED"; me->noteEnd = juce::Time::getMillisecondCounterHiRes() + 1300; me->repaint(DISPLAY); }
        else if (r == DEL) { userpresets::file(u).moveToTrash(); p.setCurrentProgram(p.program); }
        else if (r == OPEN) { userpresets::folder().createDirectory(); userpresets::folder().startAsProcess(); }
    });
}
juce::String Panel::at(juce::Point<int> p) const { return SAVE.contains(p) ? "SAVE" : NAME.contains(p) ? "THE DISPLAY" : ""; }
void Panel::mouseDown(const juce::MouseEvent &e)
{
    const auto at = e.getPosition();
    if (SAVE.contains(at)) { if (entry.isVisible()) done(true); else askName(); }
    else if (PREV.contains(at)) step(-1);
    else if (NEXT.contains(at)) step(1);
    else if (DISPLAY.contains(at)) menu();
    else done(false);
}
void Breath::tick()
{
    const auto t = panel.proc.learnsBreath() ? juce::String("MOVE A CONTROL") : breathName(panel.proc.breathBy()); const float l = panel.proc.blownNow();
    if (t != says || std::abs(l - level) > .004f) { says = t; level = l; repaint(); }
}
void Breath::paint(juce::Graphics &g)
{
    if (says.isEmpty()) says = breathName(panel.proc.breathBy());
    const auto f = panel.font(19, .06f); const float a = juce::GlyphArrangement::getStringWidth(f, "BREATH"), b = juce::GlyphArrangement::getStringWidth(f, says), gap = 14, w = (float)getWidth(), x = (w - a - gap - b) * .5f, y = 6, h = 26;
    g.setFont(f); g.setColour(PEARL.withAlpha(isMouseOver() ? 1.f : .86f)); g.drawText("BREATH", juce::Rectangle<float>(x, y, a + 4, h), juce::Justification::centredLeft, false);
    panel.hotText(g, says, { x + a + gap - 1, y, b + 2, h }, 19, .06f, 1);
    if (level < 0) return;
    const juce::Rectangle<float> r(w * .5f - 90, 37, 180, 2); g.setColour(PEARL.withAlpha(.20f)); g.fillRoundedRectangle(r, 1);
    if (level > .005f) { const auto q = r.withWidth(juce::jmax(2.f, 180 * level)); for (float e = 5; e > .5f; e -= 1) { g.setColour(ICE.withAlpha(.055f)); g.fillRoundedRectangle(q.expanded(e), 1 + e); } g.setColour(INK); g.fillRoundedRectangle(q, 1); }
}
void Breath::mouseDown(const juce::MouseEvent &)
{
    auto &p = panel.proc; if (p.learnsBreath()) { p.learnBreath(false); return; }
    enum { LEARN = 1000, OF = 10 }; const int now = p.breathBy(); juce::PopupMenu m; auto add = [&](int by, const juce::String &t) { m.addItem(OF + by, t, true, by == now); };
    m.addSectionHeader("WHAT BLOWS THE DUDUK"); add(BREATH_AUTO, "Auto: velocity, with pressure, CC 2 and CC 11"); add(BREATH_TOUCH, "Aftertouch"); add(1, "Mod wheel (CC 1)"); add(2, "Breath controller (CC 2)"); add(11, "Expression (CC 11)");
    if (now > 0 && now != 1 && now != 2 && now != 11) add(now, breathName(now));
    m.addSeparator(); m.addItem(LEARN, "Learn: move any controller");
    juce::Component::SafePointer<Breath> me(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [me](int r) { if (me == nullptr || r == 0) return; if (r == LEARN) me->panel.proc.learnBreath(true); else me->panel.proc.setBreath(r - OF); });
}
/* the two helpers are let into the wood like the writing */
void Help::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1.5f); if (isMouseOver()) { g.setColour(ICE.withAlpha(.30f)); g.fillEllipse(c); }
    g.setColour(PEARL.withAlpha(.92f)); g.drawEllipse(c.reduced(.8f), 1.8f); if (auto *p = dynamic_cast<Panel *>(getParentComponent())) g.setFont(p->font(23)); g.drawText("?", c.translated(0, .6f), juce::Justification::centred);
}
void Cup::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1.5f); if (isMouseOver()) { g.setColour(ICE.withAlpha(.30f)); g.fillEllipse(c); } g.setColour(PEARL.withAlpha(.92f)); g.drawEllipse(c.reduced(.8f), 1.9f);
    const float w = c.getWidth() * .54f, h = w * 14 / 16; const auto b = c.withSizeKeepingCentre(w, h).translated(.6f, .6f); const auto tf = juce::AffineTransform::scale(w / 16, h / 14).translated(b.getX(), b.getY()); juce::Path cup, handle;
    cup.startNewSubPath(1.2f, 3.6f); cup.lineTo(11.8f, 3.6f); cup.lineTo(11.8f, 8.0f); cup.quadraticTo(11.8f, 12.2f, 8.0f, 12.2f); cup.lineTo(5.0f, 12.2f); cup.quadraticTo(1.2f, 12.2f, 1.2f, 8.0f); cup.closeSubPath(); cup.addRoundedRectangle(0.4f, 2.4f, 12.2f, 1.5f, 0.75f);
    handle.startNewSubPath(12, 4.8f); handle.lineTo(13.2f, 4.8f); handle.quadraticTo(15.0f, 4.8f, 15.0f, 6.4f); handle.quadraticTo(15.0f, 8.1f, 13.2f, 8.1f); handle.lineTo(12, 8.1f); g.fillPath(cup, tf); g.strokePath(handle, juce::PathStrokeType(1.7f * w / 16), tf);
}
void Panel::tick(float dt)
{
    const auto m = getMouseXYRelative(); const bool looked = m != mouse && getLocalBounds().contains(m); mouse = m; float breath = 0;
    if (const int b = proc.beat(); b != beatSeen) { beatSeen = b; quiet = 0; } else quiet += dt;      /* the host stopped asking for sound in the middle of a tone: nobody plays */
    if (quiet < .6f) for (int i = 0; i < 3; i++) breath = juce::jmax(breath, proc.breathOf(i));
    window.step(dt); this->breath.tick(); rain.tick(dt, breath, looked);
    for (auto *c : controls) { auto *p = proc.param(c->param); if (std::abs(p->getValue() - c->drawn) > 1e-5f) { c->repaint(); if (c->param == shown) repaint(DISPLAY); } else if (proc.midiLearn.isLearning(p->getParameterIndex())) c->repaint(); }
    if (note.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() > noteEnd) { note = {}; repaint(DISPLAY); }
    if (seen != soundName()) { seen = soundName(); repaint(DISPLAY); }
}
void Panel::timerCallback() { const double now = juce::Time::getMillisecondCounterHiRes(); const float dt = last > 0 ? (float)juce::jlimit(0.001, 0.05, (now - last) * 0.001) : 0.016f; last = now; tick(dt); }

TrauerklossEditor::TrauerklossEditor(TrauerklossProcessor &p) : AudioProcessorEditor(p), panel(p), zoom(*this, panel, Panel::W, Panel::H, INK, NIGHT), proc(p)
{
    addAndMakeVisible(panel); zoom.setSections(Panel::sections());
    setResizable(true, true); setResizeLimits(Panel::W * 2 / 5, Panel::H * 2 / 5, Panel::W * 2, Panel::H * 2); getConstrainer()->setFixedAspectRatio((double)Panel::W / Panel::H);
    const bool kept = proc.uiScale > 0.1; double s = kept ? proc.uiScale : winsize::last(0);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) { const auto a = d->userArea; const double part = s > 0.1 ? 0.92 : 0.70, most = juce::jmin(a.getWidth() * part / Panel::W, a.getHeight() * part / Panel::H); s = s > 0.1 ? juce::jmin(s, most) : juce::jmin(1.0, most); }
    if (s <= 0.1) s = 0.8;
    s = juce::jlimit(0.4, 2.0, s); setSize(juce::roundToInt(Panel::W * s), juce::roundToInt(Panel::H * s)); ready = true; sharp();
    tips = std::make_unique<swtd::Tips>(this, "trauerkloss", kTips);
    tips->setFinder([this](juce::Component &c, juce::Point<int> at) {
        swtd::Found f; if (auto *k = dynamic_cast<tk_ui::Control *>(&c)) { f.param = proc.param(k->param); f.label = DEF[k->param].name; }
        else if (auto *b = dynamic_cast<tk_ui::Bead *>(&c)) f.label = DEF[b->param].name;
        else if (&c == &panel.window) f.label = Night::onDisc(at) != Night::NOWHERE ? "THE DROP" : "THE REED";
        else if (&c == &panel.breath) f.label = "BREATH";
        else if (&c == &panel) f.label = panel.at(at);
        return f; });
    values = std::make_unique<swtd::ValueEntry>(this, *tips);
    welcome::firstRun("TRAUERKLOSS", false);
    if (welcome::pending("TRAUERKLOSS")) {
        welcome::Card::Info i; i.plugin = "TRAUERKLOSS"; i.title = "TRAUERKLOSS"; i.signature = { "LAST CANDLE", "EMPTY CHAIR", "DEEP WATER" }; i.glow = ICE;
        card = std::make_unique<welcome::Card>(i); card->onClose = [me = juce::Component::SafePointer<TrauerklossEditor>(this)] { if (me != nullptr) me->card.reset(); }; addAndMakeVisible(*card); card->setBounds(getLocalBounds());
    }
}
TrauerklossEditor::~TrauerklossEditor() { stopTimer(); if (proc.uiScale > 0.1) winsize::remember(proc.uiScale); }
double TrauerklossEditor::wanted() const
{
    double screen = 1; if (auto *d = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())) screen = d->scale;
    return juce::jlimit(0.3, 2.5, (double)getWidth() / Panel::W * screen * (double)juce::jmax(0.1f, juce::Component::getApproximateScaleFactorForComponent(this)));
}
void TrauerklossEditor::timerCallback()      /* also when the window moves to a screen with other pixels; under a section zoom the pictures are made larger, once it has arrived */
{
    const double s = wanted(), at = zoom.zoomedSection() < 0 ? s : juce::jlimit(s, juce::jmax(s, 2.0), s * panel.getTransform().mat00 * Panel::W / juce::jmax(1, getWidth()));
    if (std::abs(at - nearBefore) < 1e-4 || nearBefore <= 0) panel.fit(at);
    nearBefore = at; startTimer(150);
}
void TrauerklossEditor::resized()
{
    const float s = (float)getWidth() / (float)Panel::W; panel.setTopLeftPosition(0, 0); zoom.resized(); if (card != nullptr) card->setBounds(getLocalBounds());
    if (ready) { proc.uiScale = s; startTimer(160); }       /* while it is drawn larger the pictures only stretch */
}
