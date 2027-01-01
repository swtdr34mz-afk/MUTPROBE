#include "fxtest.h"
enum { MUT, CUTOFF, RESO, FOLLOW, LFO, STEPS, EVOLVE, SPREAD, MIX, RATE, SHAPE, GRID, REACT, LOW, S1 };
void pluginTests()
{
    auto v = values(); for (int i : {MUT, FOLLOW, LFO, STEPS, EVOLVE, SPREAD, LOW}) v[(size_t)i] = 0;
    v[CUTOFF] = 500; v[RESO] = 0;
    const auto g = [&](double f) { return toneDb(run(v, sine(48000, 1, f, -30), 48000).L, f, 48000, 24000) + 30; };
    std::printf("  low pass at 500: 100 Hz %+.1f, 1 k %+.1f, 2 k %+.1f, 4 k %+.1f dB\n", g(100), g(1000), g(2000), g(4000)); CHECK(std::fabs(g(100)) < 4 && g(2000) - g(4000) > 20, "not four poles");
    v[RESO] = 1; const double pk = g(500) - g(100); std::printf("  RESO up: peak %+.1f dB over the floor\n", pk); CHECK(pk > 14, "no resonance");
    /* LOW KEEP: the kick's floor stays whatever the filter does */
    v = values(3); v[CUTOFF] = 30; v[STEPS] = 0; v[FOLLOW] = 0; v[MIX] = 1;
    for (double f : {45.0, 60.0}) { const double d = toneDb(run(v, sine(48000, 2, f, -9), 48000).L, f, 48000, 48000) + 9; std::printf("  KEEP: %.0f Hz %+.1f dB\n", f, d); CHECK(std::fabs(d) < 2, "the low end is not kept"); }
    /* the steps move it, EVOLVE changes it, and the same place of the song is always the same */
    v = values(); v[MUT] = 0.2f; v[EVOLVE] = 0; auto in = pad(48000, 9); auto a = run(v, in, 48000); v[EVOLVE] = 0.6f; auto b = run(v, in, 48000), c = run(v, in, 48000, 128);
    const auto diff = [](const Buf &x, const Buf &y, size_t f, size_t t) { Buf d; for (size_t i = f; i < t; i++) d.push_back(x[i] - y[i]); return rms(d) - rms(x, f, t); };
    std::printf("  EVOLVE: first round %.0f dB apart, second %.0f dB; played twice %.0f dB\n", diff(a.L, b.L, 4800, 90000), diff(a.L, b.L, 100000, 190000), diff(b.L, c.L, 4800, 400000));
    CHECK(diff(a.L, b.L, 4800, 90000) < -60, "the first round is not the own pattern"); CHECK(diff(a.L, b.L, 100000, 190000) > -25, "nothing mutates"); CHECK(diff(b.L, c.L, 4800, 400000) < -30, "not repeatable");
    /* no clicks from the steps: what is above 9 kHz on a soft pad stays far below it */
    for (int pr = 0; pr < 4; pr++) {
        auto o = run(values(pr), pad(48000, 4), 48000); fx::Biquad h1, h2; h1.hp(9000, 0.54, 48000); h2.hp(9000, 1.31, 48000); double top = 0;
        for (size_t i = 0; i < o.L.size(); i++) { const float x = h2(h1(o.L[i])); if (i > 9600) top = std::max(top, (double)std::fabs(x)); }
        const double e = 20 * std::log10(top) - rms(o.L, 48000); std::printf("  program %d on a pad: level %+.1f dB, steps %.0f dB\n", pr, rms(o.L, 48000) - rms(pad(48000, 4).L, 48000), e); CHECK(e < (pr == 3 ? -18 : -40), "program %d clicks", pr); }
    /* MUT from end to end: about as loud; and no mirrored tones */
    v = values(); v[STEPS] = 0; v[EVOLVE] = 0; v[FOLLOW] = 0; v[CUTOFF] = 2500; double lo = 99, hi = -99;
    for (float q : {0.0f, 0.25f, 0.5f, 0.75f, 1.0f}) { v[MUT] = q; const double l = rms(run(v, drums(48000, 3), 48000).L, 24000) - rms(drums(48000, 3).L, 24000), l2 = rms(run(v, pad(48000, 3), 48000).L, 24000) - rms(pad(48000, 3).L, 24000); std::printf("  MUT %.2f: drums %+.1f dB, pad %+.1f dB\n", (double)q, l, l2); lo = std::min(lo, l2); hi = std::max(hi, l2); }
    CHECK(hi - lo < 6, "MUT is a volume knob");
    v[MUT] = 1; v[CUTOFF] = 16000; v[SPREAD] = 0; v[RESO] = 0;
    { const double f = 7100; auto o = run(v, sine(48000, 2, f, -6), 48000); const double al = std::max(toneDb(o.L, 48000 - 5 * f, 48000, 48000), toneDb(o.L, std::fabs(48000 - 7 * f), 48000, 48000)) - toneDb(o.L, f, 48000, 48000); std::printf("  mirrored tones %.0f dB\n", al); CHECK(al < -45, "aliasing"); }
    /* everything up must not shriek */
    { auto w = values(3); w[MUT] = 1; w[RESO] = 1; w[FOLLOW] = 1; w[MIX] = 1; auto o = run(w, drums(48000, 6), 48000); float p = 0; for (size_t i = 0; i < o.L.size(); i++) p = std::max(p, std::max(std::fabs(o.L[i]), std::fabs(o.R[i]))); std::printf("  everything up: peak %.2f\n", (double)p); CHECK(p < 1.3f, "too hot"); }
    for (int pr = 0; pr < 4; pr++) restCheck(values(pr), fxSpec().presets[(size_t)pr].name);
}
