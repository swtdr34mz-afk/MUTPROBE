/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MUTPROBE) */
/* MUTPROBE: two dirty four-pole low passes, one for each side, and a pattern of sixteen steps that moves them. EVOLVE lets
 * the pattern mutate: every time round some steps come out different and find their way home again - always the same way at
 * the same place of the song, so a bounce is what was heard. MUT is the nerve: drive, resonance, and the two filters bend
 * each other at audio rate. LOW KEEP leads everything under 110 Hz past the filters, so a kick stays a kick. */
#include "FxCore.h"
using namespace fx;

enum { MUT, CUTOFF, RESO, FOLLOW, LFO, STEPS, EVOLVE, SPREAD, MIX, RATE, SHAPE, GRID, REACT, LOW, S1 };
static const char *const kRate[] = {"4 BARS", "2 BARS", "1 BAR", "1/2", "1/4", "1/8", "1/8T", "1/16"};
static const float kBeats[] = {16, 8, 4, 2, 1, 0.5f, 1.0f / 3, 0.25f};
static const char *const kShape[] = {"SINE", "SAW", "SQUARE", "RANDOM"};
static const char *const kGrid[] = {"1/8", "1/8T", "1/16", "1/32"};
static const float kGridBeats[] = {0.5f, 1.0f / 3, 0.25f, 0.125f};
static const char *const kReact[] = {"SNAP", "GROOVE", "SWELL"};
static const char *const kLow[] = {"FREE", "KEEP"};
#define ST(n, d) {"s" #n, "Step " #n, 0, 1, d}
static std::vector<PresetValue> with(std::vector<PresetValue> v, std::array<float, 16> s) { for (int i = 0; i < 16; i++) v.push_back({S1 + i, s[(size_t)i]}); return v; }
const Spec &fxSpec()
{
    static const Spec s{
        "MUTPROBE", "MUTPROBE", "mutprobe", "MUTATING FILTER", 0xffff3fb4u, 0, Lay::L2,
        {{"mut", "Mut", 0, 1, 0.3f}, {"cutoff", "Cutoff", 30, 16000, 320, Unit::Hz, 700}, {"reso", "Reso", 0, 1, 0.45f}, {"follow", "Follow", -1, 1, 0.2f}, {"lfo", "LFO", 0, 1, 0},
         {"steps", "Steps", 0, 1, 0.6f}, {"evolve", "Evolve", 0, 1, 0.25f, Unit::Pct, 0, nullptr, "OFF"}, {"spread", "Spread", 0, 1, 0.2f}, {"mix", "Mix", 0, 1, 1},
         {"rate", "LFO rate", 0, 7, 2, Unit::Choice, 0, kRate}, {"shape", "LFO shape", 0, 3, 0, Unit::Choice, 0, kShape}, {"grid", "Step length", 0, 3, 2, Unit::Choice, 0, kGrid}, {"react", "Follow speed", 0, 2, 1, Unit::Choice, 0, kReact}, {"low", "Low end", 0, 1, 1, Unit::Choice, 0, kLow},
         ST(1, 0.15f), ST(2, 0.35f), ST(3, 0.8f), ST(4, 0.3f), ST(5, 0.1f), ST(6, 0.5f), ST(7, 0.65f), ST(8, 0.2f), ST(9, 0.1f), ST(10, 0.4f), ST(11, 1.0f), ST(12, 0.45f), ST(13, 0.15f), ST(14, 0.7f), ST(15, 0.55f), ST(16, 0.9f)},
        MUT, "MUT", {CUTOFF, FOLLOW, STEPS, EVOLVE}, {CUTOFF, RESO, FOLLOW, LFO, STEPS, EVOLVE, SPREAD, MIX},
        {{"INIT", {}},
         {"DISCO NAP", with({{MUT, 0.15f}, {CUTOFF, 420}, {RESO, 0.55f}, {FOLLOW, 0.35f}, {LFO, 0.55f}, {STEPS, 0.15f}, {EVOLVE, 0.1f}, {SPREAD, 0.15f}, {RATE, 0}}, {0, 0.3f, 0.6f, 0.9f, 0, 0.3f, 0.6f, 0.9f, 0, 0.3f, 0.6f, 0.9f, 0, 0.3f, 0.6f, 0.9f})},
         {"CELLAR DOOR", with({{MUT, 0.45f}, {CUTOFF, 150}, {RESO, 0.7f}, {FOLLOW, 0.1f}, {LFO, 0.2f}, {STEPS, 0.75f}, {EVOLVE, 0.45f}, {SPREAD, 0.5f}, {RATE, 1}}, {0.1f, 0.2f, 0.95f, 0.1f, 0.5f, 0.1f, 0.3f, 0.8f, 0, 0.25f, 0.9f, 0.1f, 0.6f, 0.2f, 1, 0.4f})},
         {"RUST BELT", with({{MUT, 0.95f}, {CUTOFF, 260}, {RESO, 0.75f}, {FOLLOW, 0.4f}, {LFO, 0.25f}, {STEPS, 0.7f}, {EVOLVE, 0.6f}, {SPREAD, 0.9f}, {MIX, 0.9f}, {RATE, 5}, {SHAPE, 3}, {REACT, 0}}, {1, 0, 0.7f, 0, 0.9f, 0.2f, 0, 0.8f, 0, 0.6f, 1, 0.1f, 0.4f, 0, 0.95f, 0.5f})}}};
    return s;
}

static float dice(unsigned a, unsigned b) { unsigned h = a * 374761393u + b * 668265263u + 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; h *= 2654435761u; return (float)((h ^ (h >> 15)) >> 8) / 16777216.0f; }
/* the step as it is played the loop-th time round: the first time in every four rounds the pattern is itself again */
static float played(float own, float evolve, long loop, int i)
{
    const long in = ((loop % 4) + 4) % 4; if (evolve <= 0 || in == 0) return own;
    const unsigned seed = (unsigned)((loop & 255) * 16 + i);      /* (Rest begins at beat 4096: the same as the song's first bar) */
    if (dice(seed, 11) >= evolve * (0.35f + 0.2f * (float)in)) return own;
    return own + (dice(seed, 29) - own) * std::min(1.0f, 0.55f + 0.45f * evolve);
}

namespace
{
inline float bend(float x) { x = clamp(x, -3, 3); return x * (27 + x * x) / (27 + 9 * x * x); }
/* four poles round one loop, solved without a delay; the loop is where it bends, so a resonance sings instead of running away */
struct Ladder {
    float s[4] = {}; void reset() { s[0] = s[1] = s[2] = s[3] = 0; }
    float operator()(float x, float g, float k)
    {
        const float d = 1 / (1 + g), G = g * d, S = d * (G * (G * (G * s[0] + s[1]) + s[2]) + s[3]);
        float u = bend((x - k * S) / (1 + k * G * G * G * G));
        for (float &z : s) { const float v = (u - z) * G; u = v + z; z = u + v; }
        return u;
    }
};
struct Mutant : Engine {
    double sr = 48000; Ladder f[2]; Over4 os[2]; Delay dry[2], sub[2]; Split cut[2]; Biquad dc[2]; Smooth sCut, sRes, sFol, sLfo, sStep, sSpr, sMut, sMix, sLow, move[2];
    float env = 0, soft = 0, awake = 0, g[2] = {0.01f, 0.01f}, hz[2] = {100, 100}, out[2][4] = {}; int tick = 0;
    int latency() const override { return Over4::latency; }
    double tail() const override { return 2; }
    void prepare(double r, int) override
    {
        sr = r; for (auto *s : {&sCut, &sRes, &sFol, &sLfo, &sStep, &sSpr, &sMut, &sMix, &sLow}) s->prepare(sr, 25); for (auto &q : move) q.prepare(sr, 2.5f);
        for (int c = 0; c < 2; c++) { dry[c].prepare(Over4::latency); sub[c].prepare(Over4::latency); cut[c].set(110, sr); dc[c].hp(14, 0.7071, sr); }
        reset();
    }
    void reset() override
    {
        for (int c = 0; c < 2; c++) { f[c].reset(); os[c].reset(); dry[c].reset(); sub[c].reset(); cut[c].reset(); dc[c].reset(); for (float &o : out[c]) o = 0; }
        env = soft = awake = 0; tick = 0; for (auto *s : {&sCut, &sRes, &sFol, &sLfo, &sStep, &sSpr, &sMut, &sMix, &sLow, &move[0], &move[1]}) s->first = true;
    }
    static float wave(int shape, double t)
    {
        const double p = t - std::floor(t);
        switch (shape) { case 1: return 1 - 2 * (float)p; case 2: return p < 0.5 ? 1.0f : -1.0f; case 3: return 2 * dice((unsigned)((long)std::floor(t) & 255), 77) - 1; default: return std::sin(2 * PI * (float)p); }
    }
    static long round(long idx) { return idx >= 0 ? idx / 16 : -((15 - idx) / 16); }
    void process(float *L, float *R, int n, const float *p, const Host &h) override
    {
        const auto pick = [&](int i, int most) { return (int)clamp(p[i] + 0.5f, 0, (float)most); };
        const int shape = pick(SHAPE, 3), react = pick(REACT, 2); const double beat = h.beats(sr), rate = kBeats[pick(RATE, 7)], grid = kGridBeats[pick(GRID, 3)];
        static const float at[] = {1, 6, 90}, re[] = {55, 170, 700};
        const float kA = coef(at[react], sr), kR = coef(re[react], sr), kS = 1 - coef(std::max(4.0f, 0.5f * at[react]), sr), kW = coef(120, sr), kG = 1 - coef(0.12f, sr);
        float pk = 0, eMax = 0; long idx = 0;
        for (int i = 0; i < n; i++) {
            const double ppq = h.ppq + (double)i * beat; float *io[2] = {L, R};
            const float a = std::max(std::fabs(L[i]), std::fabs(R[i])); env = a + (a > env ? kA : kR) * (env - a); soft += kS * (clamp((lin2db(env) + 42) / 42, 0, 1) - soft); eMax = std::max(eMax, soft);
            awake = std::max(a > 0.0006f ? 1.0f : 0.0f, awake * kW);        /* (nothing comes in: the resonance lets go) */
            const float mut = sMut(p[MUT]), spr = sSpr(p[SPREAD]), mx = sMix(p[MIX]), keep = sLow(p[LOW] > 0.5f ? 1.0f : 0.0f), res = sRes(p[RESO]);
            const float base = sCut(std::log2(p[CUTOFF])) + sFol(p[FOLLOW]) * soft * 4.5f, dl = sLfo(p[LFO]) * 2.4f, ds = sStep(p[STEPS]) * 5.0f;
            idx = (long)std::floor(ppq / grid + 1e-7); const long loop = round(idx); const int st = (int)(idx - loop * 16); const float step = played(p[S1 + st], p[EVOLVE], loop, st) * ds;
            for (int c = 0; c < 2; c++) {
                const float to = move[c](step + dl * wave(shape, ppq / rate + (c ? 0.5 * spr : 0.0))) + base + (c ? 0.55f : -0.55f) * spr;
                if ((tick & 3) == 0) hz[c] = clamp(std::exp2(to), 25, (float)std::min(18000.0, sr * 0.42));
                const float want = PI * hz[c] / (4 * (float)sr); g[c] += kG * (want * (1 + want * want / 3) - g[c]);
            }
            tick++;
            /* MUT: three things grow together, each with its own curve. What the drive adds in level is taken off again (measured) */
            const float k = (3.3f * std::pow(res, 0.75f) + 0.55f * mut) * (0.72f + 0.28f * awake), drive = 0.55f + 4.4f * mut * mut + 0.9f * mut, fm = 0.85f * mut * mut * awake, lift = 1 + 0.55f * k, skew = 0.22f * mut;
            const float level = 1.15f / std::pow(drive, 0.78f);
            for (int c = 0; c < 2; c++) {
                float lo, hi; cut[c](io[c][i], lo, hi); int q = 0; const float in = (hi + lo * (1 - keep)) * drive * lift, *other = out[1 - c];
                float y = os[c](in, [&](float v) { const float b = std::min(1.2f, g[c] * (1 + fm * other[q])), o = f[c](v + skew * bend(v) * bend(v), b, k); out[c][q++] = bend(1.6f * o); return o; });
                y = dc[c](y) * level * 1.05f + sub[c](lo * keep); const float d = dry[c](io[c][i]); io[c][i] = d + mx * (y - d); pk = std::max(pk, std::fabs(io[c][i]));
            }
        }
        const long loop = round(idx);
        m[0] = hz[0]; m[1] = hz[1]; m[2] = eMax; m[3] = (float)(idx - loop * 16) + 1; m[4] = pk; m[5] = (float)h.bpm; for (int i = 0; i < 16; i++) m[(size_t)(16 + i)] = played(p[S1 + i], p[EVOLVE], loop, i);
    }
};
} // namespace
std::unique_ptr<Engine> fxMakeEngine() { return std::make_unique<Mutant>(); }
