// Motor de compresión de Drowzy 2Knob Comp. C++17 puro: sin JUCE, sin memoria dinámica, sin bloqueos.
#pragma once
#include <algorithm>
#include <cmath>

namespace drowzy
{
enum class Mode { smooth = 0, hard = 1 };

struct ModeSpec { double attackSeconds, releaseSeconds, kneeDb; };
inline constexpr ModeSpec smoothSpec { 0.020, 0.180, 6.0 };  // detector RMS
inline constexpr ModeSpec hardSpec   { 0.001, 0.080, 0.0 };  // detector de pico

// Ventana simétrica que mide la energía (RMS real) ANTES de aplicar ataque y relajación.
// Si 20/180 ms actuasen sobre la energía, el detector leería ~2 dB de más (casi un detector de pico).
inline constexpr ModeSpec rmsWindow  { 0.010, 0.010, 0.0 };

inline constexpr double parameterRampSeconds = 0.005;
inline constexpr double modeFadeSeconds      = 0.020;

/** Curva estática. Devuelve la reducción de ganancia en dB (siempre <= 0). */
inline double gainReductionDb (double inputDb, double thresholdDb, double ratio, double kneeDb) noexcept
{
    const double slope = 1.0 / ratio - 1.0;
    const double over  = inputDb - thresholdDb;

    if (kneeDb > 0.0 && 2.0 * std::abs (over) <= kneeDb)
    {
        const double t = over + 0.5 * kneeDb;
        return slope * t * t / (2.0 * kneeDb);
    }
    return over > 0.0 ? slope * over : 0.0;
}

/** Rampa lineal para suavizar parámetros muestra a muestra. */
class Ramp
{
public:
    void prepare (double sampleRate, double seconds) noexcept
    {
        length = std::max (1, static_cast<int> (std::lround (sampleRate * seconds)));
        snap();
    }
    void setTarget (double v) noexcept
    {
        if (v == target) return;
        target = v;
        remaining = length;
        step = (target - current) / length;
    }
    void snap() noexcept { current = target; remaining = 0; }
    double next() noexcept
    {
        if (remaining > 0) current = (--remaining == 0) ? target : current + step;
        return current;
    }

private:
    double current = 0.0, target = 0.0, step = 0.0;
    int length = 1, remaining = 0;
};

/** Seguidor de envolvente de primer orden con ataque y relajación distintos. */
class Follower
{
public:
    void prepare (double sampleRate, const ModeSpec& spec) noexcept
    {
        attack  = std::exp (-1.0 / (spec.attackSeconds  * sampleRate));
        release = std::exp (-1.0 / (spec.releaseSeconds * sampleRate));
        reset();
    }
    void reset() noexcept { state = 0.0; }
    double process (double x) noexcept
    {
        const double c = x > state ? attack : release;
        state = x + c * (state - x);
        if (state < 1.0e-30) state = 0.0;  // evita números denormales
        return state;
    }

private:
    double attack = 0.0, release = 0.0, state = 0.0;
};

class CompressorEngine
{
public:
    static constexpr int maxChannels = 2;

    void prepare (double sampleRate) noexcept
    {
        for (auto& f : energy) f.prepare (sampleRate, rmsWindow);
        for (auto& f : rms)  f.prepare (sampleRate, smoothSpec);
        for (auto& f : peak) f.prepare (sampleRate, hardSpec);
        threshold.prepare (sampleRate, parameterRampSeconds);
        ratio.prepare (sampleRate, parameterRampSeconds);
        modeMix.prepare (sampleRate, modeFadeSeconds);
    }

    /** Vacía los detectores y salta a los parámetros actuales. */
    void reset() noexcept
    {
        for (auto& f : energy) f.reset();
        for (auto& f : rms)  f.reset();
        for (auto& f : peak) f.reset();
        threshold.snap();
        ratio.snap();
        modeMix.snap();
    }

    void setParameters (double thresholdDb, double newRatio, Mode mode) noexcept
    {
        threshold.setTarget (std::clamp (thresholdDb, -60.0, 0.0));
        ratio.setTarget (std::clamp (newRatio, 1.0, 20.0));
        modeMix.setTarget (mode == Mode::hard ? 1.0 : 0.0);
    }

    /** Procesa en el propio buffer, mono o estéreo con detección vinculada. Latencia: 0. */
    template <typename Sample>
    void process (Sample* const* channels, int numChannels, int numSamples) noexcept
    {
        const int n = std::min (numChannels, maxChannels);

        for (int i = 0; i < numSamples; ++i)
        {
            const double t = threshold.next(), r = ratio.next(), mix = modeMix.next();
            double rmsLevel = 0.0, peakLevel = 0.0;

            // Los dos detectores corren siempre: así el cambio de modo no arranca "en frío".
            for (int ch = 0; ch < n; ++ch)
            {
                double x = static_cast<double> (channels[ch][i]);
                if (! std::isfinite (x)) x = 0.0;  // un NaN no debe envenenar el detector
                rmsLevel   = std::max (rmsLevel,   rms[ch].process (std::sqrt (energy[ch].process (x * x))));
                peakLevel  = std::max (peakLevel,  peak[ch].process (std::abs (x)));
            }

            double gain = 0.0;
            if (mix < 1.0)
                gain += (1.0 - mix) * toGain (20.0 * std::log10 (std::max (rmsLevel, 1.0e-10)), t, r, smoothSpec.kneeDb);
            if (mix > 0.0)
                gain += mix * toGain (20.0 * std::log10 (std::max (peakLevel, 1.0e-10)), t, r, hardSpec.kneeDb);

            for (int ch = 0; ch < n; ++ch)
                channels[ch][i] = static_cast<Sample> (channels[ch][i] * gain);
        }
    }

private:
    static double toGain (double levelDb, double t, double r, double knee) noexcept
    {
        const double gr = gainReductionDb (levelDb, t, r, knee);
        return gr < 0.0 ? std::pow (10.0, gr / 20.0) : 1.0;
    }

    Follower energy[maxChannels], rms[maxChannels], peak[maxChannels];
    Ramp threshold, ratio, modeMix;
};
} // namespace drowzy
