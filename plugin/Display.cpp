/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MUTPROBE) */
/* The pattern as a strand of DNA: sixteen rungs, as long as the step is high, held by two strands - the left and the right
 * filter. Rungs are dragged; one that has mutated glows white and leaves its own length behind as a shadow. The line at the
 * bottom are five switches: a click goes on to the next, with shift to the one before, a right click opens MIDI learn. */
#include "FxCanvas.h"
#include "FxProcessor.h"
using juce::Colour;

namespace
{
enum { RATE = 9, SHAPE, GRID, REACT, LOW, S1 };
struct Pic : FxDisplay {
    static constexpr int N = 16, F = 5; static constexpr float X0 = 9, MID = 47, H0 = 4.5f, H1 = 22;
    float own[N] = {}, now[N] = {}, heat[N] = {}, hz[2] = {300, 300}, env = 0, A = 290, shown = -1, t = 0; int step = -1, drag = -1, count = 0, sel[F] = {}, still = 0; bool run = false;
    static constexpr int ids[F] = {GRID, RATE, SHAPE, REACT, LOW};
    float w() const { return (A - 2 * X0) / N; }
    float cx(int i) const { return X0 + w() * ((float)i + 0.5f); }
    static float half(float v) { return H0 + v * H1; }
    /* the strand's half width between the rungs, and its turn: on every rung it is at the very top or bottom, between them it crosses */
    float width(float x) const { const float q = (x - X0) / w() - 0.5f; const int i = (int)std::floor(q); const float f = q - (float)i, e = f * f * (3 - 2 * f); const auto at = [&](int k) { return half(now[juce::jlimit(0, N - 1, k)]); }; return at(i) + (at(i + 1) - at(i)) * e; }
    juce::Point<float> strand(float x, float side) const { const float q = (x - X0) / w() - 0.5f; return {x, MID - side * width(x) * std::cos(q * fx::PI)}; }
    bool advance(const fx::View &v) override
    {
        float s = 0; t += v.dt; count = 0; const float lv = v.meter(4); run = lv > 0.0007f; step = run ? (int)(v.meter(3) + 0.5f) - 1 : -1;
        for (int i = 0; i < N; i++) {
            own[i] = v.value(S1 + i); const float to = run ? v.meter(16 + i) : own[i]; count += std::abs(to - own[i]) > 0.01f; now[i] += (to - now[i]) * 0.35f; const float h = juce::jmin(1.0f, std::abs(now[i] - own[i]) * 4) * (run ? 1.0f : 0.0f); heat[i] += (h - heat[i]) * 0.25f; s += now[i] * (float)(i + 3) + heat[i] * 2 + own[i];
        }
        for (int c = 0; c < 2; c++) hz[c] *= std::pow((v.meter(c) > 1 ? v.meter(c) : v.value(1)) / hz[c], 0.5f);
        env += (v.meter(2) - env) * 0.3f; for (int k = 0; k < F; k++) { sel[k] = (int)(v.value(ids[k]) + 0.5f); s += (float)(sel[k] * (k + 1) * 7); }
        s += env * 5 + std::log2(hz[0] * hz[1]) + (float)step * 3 + (float)drag; still = std::abs(s - shown) < 0.004f ? still + 1 : 0; shown = s; return still < 3;
    }
    static constexpr float FY = 88.5f;
    float fx0() const { return 20; }
    float cell(int k) const { static constexpr float at[F + 1] = {0, 0.185f, 0.405f, 0.60f, 0.845f, 1.0f}; return fx0() + (A - fx0() - X0) * at[k]; }
    int cellAt(float x) const { int k = 0; while (k < F - 1 && x >= cell(k + 1) - 4) k++; return k; }
    void mouse(const juce::MouseEvent &e, float x, float y, int what) override
    {
        const bool foot = y > 79; const int k = cellAt(x), i = juce::jlimit(0, N - 1, (int)((x - X0) / w()));
        if (e.mods.isPopupMenu()) {
            if (auto *c = e.eventComponent; what == 0 && c != nullptr)
                if (auto *ed = c->findParentComponentOfClass<juce::AudioProcessorEditor>())
                    if (auto *proc = dynamic_cast<FxProcessor *>(ed->getAudioProcessor())) swtd::MidiLearn::showMenuFor(*c, proc->param(foot ? ids[k] : S1 + i));
            return;
        }
        const float v = juce::jlimit(0.0f, 1.0f, (std::abs(y - MID) - H0) / H1);
        if (what == 0 && foot) { const int most = (int)fxSpec().params[(size_t)ids[k]].max; const int n = (sel[k] + (e.mods.isShiftDown() ? most : 1)) % (most + 1); sel[k] = n; edit(ids[k], 0, 0); edit(ids[k], (float)n / (float)most, 1); edit(ids[k], 0, 2); return; }
        if (what == 0) { drag = i; edit(S1 + drag, 0, 0); edit(S1 + drag, v, 1); }
        else if (drag >= 0) {
            if (what == 1 && i != drag) { edit(S1 + drag, 0, 2); drag = i; edit(S1 + drag, 0, 0); }     /* (draws on over the others) */
            if (what == 1) edit(S1 + drag, v, 1); else { edit(S1 + drag, 0, 2); drag = -1; }
        }
    }
    void draw(const fx::View &v, const fx::Layer &layer) override
    {
        const auto white = [](fx::Canvas &c, float k) { return c.a.interpolatedWith(juce::Colours::white, k); };
        layer([&](fx::Canvas &c) {
            A = c.A; juce::ColourGradient g(c.a.withMultipliedBrightness(0.10f + 0.10f * env), A * 0.5f, MID, Colour(0xff050104), A * 0.5f, MID + A * 0.42f, true); c.g.setGradientFill(g); c.g.fillAll();
            for (int i = 0; i <= N; i += 4) c.line(X0 + w() * (float)i, 23, X0 + w() * (float)i, 72, 0.25f, c.a.withAlpha(0.20f)); c.line(X0, MID, A - X0, MID, 0.22f, c.a.withAlpha(0.22f));
            if (step >= 0) { const float x = cx(step); c.g.setGradientFill({c.a.withAlpha(0.22f), x, MID, c.a.withAlpha(0.0f), x, MID - 31, false}); c.g.fillRect(x - w() / 2, 16.0f, w(), 31.0f); c.g.setGradientFill({c.a.withAlpha(0.22f), x, MID, c.a.withAlpha(0.0f), x, MID + 31, false}); c.g.fillRect(x - w() / 2, MID, w(), 31.0f); }
        }, 0);
        /* what the step was before it mutated */
        layer([&](fx::Canvas &c) { for (int i = 0; i < N; i++) if (heat[i] > 0.08f) { const float h = half(own[i]); for (float s : {-1.0f, 1.0f}) c.line(cx(i) - 2.6f, MID + s * h, cx(i) + 2.6f, MID + s * h, 0.8f, c.a.withAlpha(0.75f * heat[i])); } }, 0.2f);
        /* the strand that lies behind, the rungs, the strand in front: they change places at every crossing */
        const auto piece = [&](float side, bool front) { juce::Path p; bool on = false; const int M = N * 24; for (int k = 0; k <= M; k++) { const float x = X0 + (A - 2 * X0) * (float)k / (float)M, q = (x - X0) / w() - 0.5f; const bool f = side * std::sin(q * fx::PI) >= 0; const auto pt = strand(x, side); if (f != front) { if (on) p.lineTo(pt); on = false; continue; } if (on) p.lineTo(pt); else p.startNewSubPath(pt); on = true; } return p; };
        layer([&](fx::Canvas &c) { c.stroke(piece(1, false), 1.0f, c.a.withMultipliedBrightness(0.55f)); c.stroke(piece(-1, false), 1.0f, c.a.withMultipliedBrightness(0.40f)); }, 0.25f);
        layer([&](fx::Canvas &c) {
            for (int i = 0; i < N; i++) {
                const float h = half(now[i]) - 0.6f, x = cx(i), b = i == step ? 1.0f : 0.0f, l = drag == i ? 0.5f : 0.0f, ww = 1.7f + 0.7f * b; const auto up = white(c, juce::jmin(1.0f, 0.12f + 0.75f * heat[i] + 0.6f * b + l)), dn = up.withMultipliedBrightness(0.62f + 0.38f * b);
                c.g.setColour(i % 2 ? dn : up); c.g.fillRect(x - ww / 2, MID - h, ww, h - 0.7f); c.g.setColour(i % 2 ? up : dn); c.g.fillRect(x - ww / 2, MID + 0.7f, ww, h - 0.7f);
            }
        }, 0.85f);
        layer([&](fx::Canvas &c) { c.stroke(piece(1, true), 1.9f, c.hi); c.stroke(piece(-1, true), 1.9f, c.a); }, 0.95f);
        layer([&](fx::Canvas &c) { for (int i = 0; i < N; i++) for (float s : {-1.0f, 1.0f}) { const float y = MID + s * half(now[i]), r = i == step ? 2.5f : 1.8f; c.dot(cx(i), y, r, i == step || heat[i] > 0.5f ? juce::Colours::white : white(c, 0.45f)); } }, 0.7f);
        layer([&](fx::Canvas &c) {
            const auto f = [](float q) { return q >= 1000 ? juce::String(q / 1000, 1) + "k" : juce::String(juce::roundToInt(q)); };
            c.text("L  " + f(hz[0]), X0, 12.5f, 7.2f, c.hi); c.text("R  " + f(hz[1]), X0 + 34, 12.5f, 7.2f, c.hi); const int n = count; c.text(n ? juce::String(n) + (n == 1 ? " MUTATION" : " MUTATIONS") : juce::String("DRAG THE RUNGS"), A - 18, 12.5f, 7.0f, n ? c.hi : c.a, 1);
            static const char *cap[F] = {"STEP", "LFO", "WAVE", "REACT", "LOW"};
            for (int k = 0; k < F; k++) { const float x = cell(k); const auto &p = v.spec.params[(size_t)ids[k]]; c.text(cap[k], x, FY + 2.5f, 6.0f, c.a.withAlpha(0.85f)); c.text(p.names[juce::jlimit(0, (int)p.max, sel[k])], x + (k == 0 ? 16.0f : k == 1 ? 13.0f : k == 4 ? 14.5f : 19.0f), FY + 2.5f, 7.4f, c.hi, 0, true); }
        }, 0.4f);
    }
};
} // namespace
std::unique_ptr<FxDisplay> fxMakeDisplay() { return std::make_unique<Pic>(); }
