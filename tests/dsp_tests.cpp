#include "../Source/DSP/CompressorEngine.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <new>
#include <vector>

static long allocations = 0;
void* operator new (std::size_t n) { ++allocations; if (void* p = std::malloc (n)) return p; throw std::bad_alloc(); }
void operator delete (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }

using namespace drowzy;
using Signal = std::vector<float>;
static int failures = 0, checks = 0;
#define CHECK(c) do { ++checks; if (! (c)) { ++failures; std::printf ("FALLA linea %d: %s\n", __LINE__, #c); } } while (false)

static const double pi = std::acos (-1.0);
static double lin (double db) { return std::pow (10.0, db / 20.0); }
static double toDb (double x) { return 20.0 * std::log10 (x); }

static CompressorEngine make (double sr, double t, double r, Mode m)
{
    CompressorEngine e;
    e.prepare (sr);
    e.setParameters (t, r, m);
    e.reset();
    return e;
}
static void run (CompressorEngine& e, Signal& x) { float* c[] { x.data() }; e.process (c, 1, (int) x.size()); }
static Signal sine (double sr, double seconds, double db, double hz = 1000.0)
{
    Signal x ((size_t) (sr * seconds));
    for (size_t i = 0; i < x.size(); ++i) x[i] = (float) (lin (db) * std::sin (2.0 * pi * hz * (double) i / sr));
    return x;
}
/** Reducción (dB) tras 3 s de señal constante: ahí pico y RMS coinciden con la amplitud. */
static double settledGr (double sr, double in, double t, double r, Mode m)
{
    auto e = make (sr, t, r, m);
    Signal x ((size_t) (sr * 3), (float) lin (in));
    run (e, x);
    return toDb (x.back()) - in;
}

int main()
{
    for (double sr : { 44100.0, 48000.0, 88200.0, 96000.0 })          // prueba 13
        for (Mode m : { Mode::smooth, Mode::hard })
        {
            for (double t : { -60.0, -30.0, 0.0 })                     // 1: ratio 1:1
                CHECK (std::abs (settledGr (sr, -3, t, 1, m)) < 1e-4);
            CHECK (std::abs (settledGr (sr, -30, -18, 4, m)) < 1e-4);  // 2: bajo el umbral
            CHECK (std::abs (settledGr (sr, -6, -18, 4, m) + 9.0) < 0.01); // 3: formula

            double prev = 0.0;                                         // 4: bajar umbral
            for (double t : { -10.0, -20.0, -30.0, -40.0 })
            { const double g = settledGr (sr, -6, t, 4, m); CHECK (g < prev); prev = g; }
            prev = 0.0;                                                // 5: subir ratio
            for (double r : { 2.0, 4.0, 8.0, 20.0 })
            { const double g = settledGr (sr, -6, -18, r, m); CHECK (g < prev); prev = g; }
        }

    // 6 y 7: rodilla suave frente a rodilla dura, y continuidad
    CHECK (std::abs (settledGr (48000, -18, -18, 4, Mode::smooth) + 0.5625) < 0.01);
    CHECK (std::abs (settledGr (48000, -18, -18, 4, Mode::hard)) < 0.01);
    for (double edge : { -21.0, -15.0 })
        CHECK (std::abs (gainReductionDb (edge - 1e-7, -18, 4, 6) - gainReductionDb (edge + 1e-7, -18, 4, 6)) < 1e-6);

    // Tiempos medidos a todas las frecuencias
    for (double sr : { 44100.0, 48000.0, 88200.0, 96000.0 })
    {
        Follower f; f.prepare (sr, hardSpec);
        double v = 0; for (int i = 0; i < (int) std::lround (sr * 0.001); ++i) v = f.process (1.0);
        CHECK (std::abs (v - 0.632) < 0.01);
        for (int i = 0; i < (int) std::lround (sr * 0.080); ++i) v = f.process (0.0);
        CHECK (std::abs (v - 0.632 * 0.368) < 0.01);
    }

    // Comportamiento con un tono (se informa del desfase real del detector RMS)
    {
        auto s = make (48000, -30, 4, Mode::smooth), h = make (48000, -30, 4, Mode::hard);
        auto a = sine (48000, 3, -6), b = a;
        run (s, a); run (h, b);
        double pa = 0, pb = 0;
        for (size_t i = a.size() - 4800; i < a.size(); ++i)
        { pa = std::max (pa, std::abs ((double) a[i])); pb = std::max (pb, std::abs ((double) b[i])); }
        const double grS = toDb (pa) + 6, grH = toDb (pb) + 6;
        const double seen = -30 + grS / -0.75;
        std::printf ("Seno 1 kHz a -6 dBFS: Smooth %.2f dB, Hard %.2f dB. Smooth lee %.2f dBFS (RMS real -9.01)\n", grS, grH, seen);
        CHECK (grH < grS);
        CHECK (std::abs (seen + 9.01) < 0.2);                       // 6: es RMS de verdad
    }

    // Rizado de ganancia en graves (origen de distorsión armónica)
    for (Mode m : { Mode::smooth, Mode::hard })
    {
        auto e = make (48000, -30, 4, m);
        auto x = sine (48000, 3, -6, 50.0); const auto x0 = x; run (e, x);
        double lo = 1e9, hi = -1e9;
        for (size_t i = x.size() - 9600; i < x.size(); ++i)
            if (std::abs (x0[i]) > 0.1f) { const double g = toDb (x[i] / x0[i]); lo = std::min (lo, g); hi = std::max (hi, g); }
        std::printf ("Rizado de ganancia a 50 Hz (%s): %.2f dB\n", m == Mode::hard ? "Hard" : "Smooth", hi - lo);
    }

    // 8: cambio de modo y de parámetros sin saltos de ganancia
    for (double sr : { 44100.0, 96000.0 })
    {
        auto e = make (sr, -30, 8, Mode::smooth);
        double previous = 1.0, worst = 0.0;
        for (int i = 0; i < (int) sr * 2; ++i)
        {
            if (i % (int) (sr * 0.25) == 0)
            {
                const int k = i / (int) (sr * 0.25);
                e.setParameters (k < 4 ? -30 : -20, k < 6 ? 8 : 3, k % 2 ? Mode::hard : Mode::smooth);
            }
            float v = 0.5f; float* c[] { &v }; e.process (c, 1, 1);
            const double g = v / 0.5;
            if (i > (int) (sr * 0.2)) worst = std::max (worst, std::abs (g - previous));
            previous = g;
        }
        std::printf ("Mayor salto de ganancia por muestra al conmutar (%.0f Hz): %.5f\n", sr, worst);
        CHECK (worst < 0.005);
    }

    // 9: estéreo vinculado
    for (Mode m : { Mode::smooth, Mode::hard })
    {
        auto e = make (48000, -24, 6, m);
        auto l = sine (48000, 1, -3), r = sine (48000, 1, -30);
        const auto l0 = l, r0 = r;
        float* c[] { l.data(), r.data() };
        e.process (c, 2, (int) l.size());
        for (size_t i = 24000; i < l.size(); ++i)
            if (std::abs (l0[i]) > 0.1f) CHECK (std::abs (l[i] / l0[i] - r[i] / r0[i]) < 1e-5f);
    }

    // 10: silencio y valores extremos
    for (Mode m : { Mode::smooth, Mode::hard })
    {
        auto e = make (48000, -60, 20, m);
        Signal z (4800, 0.0f); run (e, z);
        for (float v : z) CHECK (v == 0.0f);
        Signal bad { std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(), 1e-38f, 1e30f };
        run (e, bad);
        Signal after (4800, 0.25f); run (e, after);
        for (float v : after) CHECK (std::isfinite (v));
    }

    // Sin latencia, sin recorte, independiente del tamaño de bloque y sin reservas de memoria
    {
        auto e = make (48000, 0, 1, Mode::hard);
        Signal x { 4.0f, -4.0f, 0.0f }; run (e, x);
        CHECK (x[0] == 4.0f && x[1] == -4.0f);

        auto a = make (48000, -30, 4, Mode::smooth), b = make (48000, -30, 4, Mode::smooth);
        auto whole = sine (48000, 1, -6), parts = whole;
        run (a, whole);
        const long before = allocations;
        for (size_t at = 0, n = 1; at < parts.size(); at += n, n = n % 977 + 13)
        { float* c[] { parts.data() + at }; b.process (c, 1, (int) std::min (n, parts.size() - at)); }
        b.setParameters (-10, 2, Mode::hard);
        CHECK (allocations == before);
        CHECK (whole == parts);
    }

    std::printf ("%d comprobaciones, %d fallos\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
