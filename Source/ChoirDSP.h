// HOMIES (LE2NY) — moteur DSP (C++ pur, sans dépendance JUCE)
// 1) Un vocodeur de phase analyse la voix une seule fois par trame,
//    puis synthétise plusieurs "timbres" (hauteur + formants indépendants).
// 2) Chaque timbre alimente une ligne à retard partagée, dans laquelle
//    lisent N "chanteurs" (retard, dérive de justesse, gain, pan, filtre).
#pragma once

#include <vector>
#include <cmath>
#include <complex>
#include <cstdint>
#include <algorithm>
#include <functional>

namespace choir
{
static constexpr double kPi = 3.14159265358979323846;

//==============================================================================
// FFT complexe radix-2 (avant : e^-i, inverse : e^+i, non normalisée)
class FFT
{
public:
    void prepare (int n)
    {
        size = n;
        levels = 0;
        while ((1 << levels) < n) ++levels;
        rev.resize ((size_t) n);
        for (int i = 0; i < n; ++i)
        {
            int r = 0;
            for (int b = 0; b < levels; ++b)
                if (i & (1 << b)) r |= 1 << (levels - 1 - b);
            rev[(size_t) i] = r;
        }
        tw.resize ((size_t) n / 2);
        for (int i = 0; i < n / 2; ++i)
            tw[(size_t) i] = std::polar (1.0, -2.0 * kPi * i / n);
    }

    void transform (std::complex<double>* x, bool inverse) const
    {
        for (int i = 0; i < size; ++i)
        {
            const int r = rev[(size_t) i];
            if (r > i) std::swap (x[i], x[r]);
        }
        for (int len = 2; len <= size; len <<= 1)
        {
            const int half = len / 2;
            const int step = size / len;
            for (int i = 0; i < size; i += len)
                for (int j = 0; j < half; ++j)
                {
                    auto w = tw[(size_t) (j * step)];
                    if (inverse) w = std::conj (w);
                    const auto u = x[i + j];
                    const auto v = x[i + j + half] * w;
                    x[i + j] = u + v;
                    x[i + j + half] = u - v;
                }
        }
    }

    int getSize() const { return size; }

private:
    int size = 0, levels = 0;
    std::vector<int> rev;
    std::vector<std::complex<double>> tw;
};

//==============================================================================
// Vocodeur de phase multi-sorties avec préservation / décalage des formants
// (enveloppe spectrale par lissage cepstral).
class VocoderBank
{
public:
    void prepare (double sampleRate, int fftSize, int oversampling, int numOutputs)
    {
        sr = sampleRate;
        N = fftSize;
        osamp = oversampling;
        step = N / osamp;
        latency = N - step;
        half = N / 2;
        fft.prepare (N);

        inFifo.assign ((size_t) N, 0.0f);
        buf.assign ((size_t) N, {});
        cep.assign ((size_t) N, {});
        window.resize ((size_t) N);
        for (int k = 0; k < N; ++k)
            window[(size_t) k] = 0.5 - 0.5 * std::cos (2.0 * kPi * k / N);

        lastPhase.assign ((size_t) half + 1, 0.0);
        anaMag.assign ((size_t) half + 1, 0.0);
        anaFreq.assign ((size_t) half + 1, 0.0);
        env.assign ((size_t) half + 1, 1.0);
        logMag.assign ((size_t) half + 1, 0.0);
        logEnv.assign ((size_t) half + 1, 0.0);
        synMag.assign ((size_t) half + 1, 0.0);
        synFreq.assign ((size_t) half + 1, 0.0);

        // Ordre cepstral ~ sr / (2 * f0 max), avec f0 max ~ 350 Hz
        lifter = std::max (8, (int) std::lround (sampleRate / 700.0));
        lifter = std::min (lifter, half - 1);

        // détection de hauteur (YIN, signal décimé par 2)
        yinDecim = sampleRate > 60000.0 ? 4 : 2;
        yinLen = N / yinDecim;
        yinBuf.assign ((size_t) yinLen, 0.0f);
        yinDiff.assign ((size_t) yinLen / 2 + 1, 0.0f);
        lastF0 = 0.0;

        outs.assign ((size_t) numOutputs, {});
        for (auto& o : outs)
        {
            o.outFifo.assign ((size_t) N, 0.0f);
            o.accum.assign ((size_t) N * 2, 0.0);
            o.sumPhase.assign ((size_t) half + 1, 0.0);
        }
        rover = latency;
    }

    int getLatency() const { return latency; }
    int getNumOutputs() const { return (int) outs.size(); }

    void setOutput (int i, double pitchRatio, double formantRatio)
    {
        outs[(size_t) i].pitch = pitchRatio;
        outs[(size_t) i].formant = formantRatio;
    }

    void setOutputActive (int i, bool a) { outs[(size_t) i].active = a; }

    // Appelé à chaque trame, avant la synthèse, avec la fréquence fondamentale
    // détectée (0 si non voisé). Sert à régler les harmonies trame par trame.
    std::function<void (double f0)> onFrame;
    double getLastF0() const { return lastF0; }

    // in : n échantillons ; outPtrs[i] : n échantillons pour chaque sortie
    void process (const float* in, float* const* outPtrs, int n)
    {
        for (int s = 0; s < n; ++s)
        {
            inFifo[(size_t) rover] = in[s];
            for (size_t o = 0; o < outs.size(); ++o)
                outPtrs[o][s] = outs[o].outFifo[(size_t) (rover - latency)];

            if (++rover >= N)
            {
                rover = latency;
                processFrame();
            }
        }
    }

private:
    struct Output
    {
        double pitch = 1.0, formant = 1.0;
        bool active = true;
        std::vector<float> outFifo;
        std::vector<double> accum, sumPhase;
    };

    void processFrame()
    {
        const double freqPerBin = sr / N;
        const double expct = 2.0 * kPi * step / N;

        // ---- Analyse (une seule fois pour toutes les sorties)
        for (int k = 0; k < N; ++k)
            buf[(size_t) k] = { inFifo[(size_t) k] * window[(size_t) k], 0.0 };
        fft.transform (buf.data(), false);

        for (int k = 0; k <= half; ++k)
        {
            const auto c = buf[(size_t) k];
            const double mag = 2.0 * std::abs (c);
            const double ph = std::arg (c);
            double tmp = ph - lastPhase[(size_t) k];
            lastPhase[(size_t) k] = ph;
            tmp -= k * expct;
            tmp = std::remainder (tmp, 2.0 * kPi);
            tmp = osamp * tmp / (2.0 * kPi);
            anaMag[(size_t) k] = mag;
            anaFreq[(size_t) k] = (k + tmp) * freqPerBin;
        }

        computeEnvelope();

        lastF0 = detectPitch();
        if (onFrame) onFrame (lastF0);

        // magnitudes "blanchies" (sans formants)
        for (int k = 0; k <= half; ++k)
            anaMag[(size_t) k] /= env[(size_t) k];

        // ---- Synthèse pour chaque sortie
        for (auto& o : outs)
        {
            if (! o.active)
            {
                shiftOutput (o);
                continue;
            }

            std::fill (synMag.begin(), synMag.end(), 0.0);
            std::fill (synFreq.begin(), synFreq.end(), 0.0);

            for (int k = 0; k <= half; ++k)
            {
                const int idx = (int) std::lround (k * o.pitch);
                if (idx > half || idx < 0) break;
                if (anaMag[(size_t) k] > synMag[(size_t) idx] || synMag[(size_t) idx] == 0.0)
                    synFreq[(size_t) idx] = anaFreq[(size_t) k] * o.pitch;
                synMag[(size_t) idx] += anaMag[(size_t) k];
            }

            // ré-application de l'enveloppe, déplacée d'un facteur "formant"
            for (int k = 0; k <= half; ++k)
            {
                const double pos = k / o.formant;
                double e = 0.0;
                if (pos < half)
                {
                    const int i0 = (int) pos;
                    const double fr = pos - i0;
                    e = env[(size_t) i0] * (1.0 - fr) + env[(size_t) i0 + 1] * fr;
                }
                synMag[(size_t) k] *= e;
            }

            for (int k = 0; k <= half; ++k)
            {
                double tmp = synFreq[(size_t) k] / freqPerBin - k;
                tmp = 2.0 * kPi * tmp / osamp + k * expct;
                o.sumPhase[(size_t) k] = std::remainder (o.sumPhase[(size_t) k] + tmp, 2.0 * kPi);
                buf[(size_t) k] = std::polar (synMag[(size_t) k], o.sumPhase[(size_t) k]);
            }
            for (int k = half + 1; k < N; ++k)
                buf[(size_t) k] = {};

            fft.transform (buf.data(), true);

            const double norm = 2.0 / (half * osamp);
            for (int k = 0; k < N; ++k)
                o.accum[(size_t) k] += window[(size_t) k] * buf[(size_t) k].real() * norm;

            shiftOutput (o);
        }

        for (int k = 0; k < latency; ++k)
            inFifo[(size_t) k] = inFifo[(size_t) (k + step)];
    }

    void shiftOutput (Output& o)
    {
        for (int k = 0; k < step; ++k)
            o.outFifo[(size_t) k] = (float) o.accum[(size_t) k];
        std::move (o.accum.begin() + step, o.accum.end(), o.accum.begin());
        std::fill (o.accum.end() - step, o.accum.end(), 0.0);
    }

    // YIN : renvoie f0 en Hz, ou 0 si la trame n'est pas voisée
    double detectPitch()
    {
        double energy = 0.0;
        for (int i = 0; i < yinLen; ++i)
        {
            float acc = 0.0f;
            for (int j = 0; j < yinDecim; ++j) acc += inFifo[(size_t) (i * yinDecim + j)];
            yinBuf[(size_t) i] = acc / (float) yinDecim;
            energy += (double) yinBuf[(size_t) i] * yinBuf[(size_t) i];
        }
        if (energy / yinLen < 1.0e-6) return 0.0;   // silence (~ -60 dBFS)

        const double dsr = sr / yinDecim;
        const int W = yinLen / 2;
        const int minLag = std::max (2, (int) (dsr / 1000.0));
        const int maxLag = std::min (W, (int) (dsr / 65.0));

        yinDiff[0] = 1.0f;
        double running = 0.0;
        int best = -1;
        for (int tau = 1; tau <= maxLag; ++tau)
        {
            double d = 0.0;
            for (int i = 0; i < W; ++i)
            {
                const double x = yinBuf[(size_t) i] - yinBuf[(size_t) (i + tau)];
                d += x * x;
            }
            running += d;
            yinDiff[(size_t) tau] = (float) (running > 0.0 ? d * tau / running : 1.0);
        }
        for (int tau = minLag; tau <= maxLag; ++tau)
        {
            if (yinDiff[(size_t) tau] < 0.15f)
            {
                while (tau + 1 <= maxLag && yinDiff[(size_t) tau + 1] < yinDiff[(size_t) tau]) ++tau;
                best = tau;
                break;
            }
        }
        if (best < 0) return 0.0;

        // interpolation parabolique
        double t = best;
        if (best > 1 && best < maxLag)
        {
            const double a = yinDiff[(size_t) best - 1], b = yinDiff[(size_t) best], c = yinDiff[(size_t) best + 1];
            const double den = a - 2 * b + c;
            if (std::abs (den) > 1e-12) t += 0.5 * (a - c) / den;
        }
        return dsr / t;
    }

    int yinDecim = 2, yinLen = 1024;
    double lastF0 = 0.0;
    std::vector<float> yinBuf, yinDiff;

    // "True envelope" : lissage cepstral itératif qui épouse les pics harmoniques
    void computeEnvelope()
    {
        for (int k = 0; k <= half; ++k)
        {
            logMag[(size_t) k] = std::log (anaMag[(size_t) k] + 1.0e-9);
            logEnv[(size_t) k] = logMag[(size_t) k];
        }
        for (int it = 0; it < kEnvIterations; ++it)
        {
            for (int k = 0; k <= half; ++k)
            {
                const double target = std::max (logMag[(size_t) k], it == 0 ? logMag[(size_t) k] : logEnv[(size_t) k]);
                cep[(size_t) k] = { target, 0.0 };
                if (k > 0 && k < half) cep[(size_t) (N - k)] = { target, 0.0 };
            }
            fft.transform (cep.data(), true);
            const double inv = 1.0 / N;
            for (int k = 0; k < N; ++k)
            {
                const int q = std::min (k, N - k);
                double w = 0.0;
                if (q < lifter) w = 1.0;
                else if (q == lifter) w = 0.5;
                cep[(size_t) k] = { cep[(size_t) k].real() * inv * w, 0.0 };
            }
            fft.transform (cep.data(), false);
            for (int k = 0; k <= half; ++k)
                logEnv[(size_t) k] = cep[(size_t) k].real();
        }
        for (int k = 0; k <= half; ++k)
            env[(size_t) k] = std::exp (std::max (logEnv[(size_t) k], logMag[(size_t) k] - 3.0));
    }

    static constexpr int kEnvIterations = 4;
    std::vector<double> logMag, logEnv;

    double sr = 48000.0;
    int N = 2048, osamp = 4, step = 512, latency = 1536, half = 1024, rover = 0, lifter = 50;
    FFT fft;
    std::vector<float> inFifo;
    std::vector<std::complex<double>> buf, cep;
    std::vector<double> window, lastPhase, anaMag, anaFreq, env, synMag, synFreq;
    std::vector<Output> outs;
};

//==============================================================================
// Petits outils
struct Rng
{
    uint32_t s;
    explicit Rng (uint32_t seed = 1) : s (seed ? seed : 1) {}
    float next01() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s >> 8) * (1.0f / 16777216.0f); }
    float range (float a, float b) { return a + (b - a) * next01(); }
};

struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void reset() { z1 = z2 = 0; }
    float process (float x)
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return (float) y;
    }
    void setHighPass (double sr, double f, double q = 0.707)
    {
        const double w = 2 * kPi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q), a0 = 1 + al;
        b0 = (1 + c) / 2 / a0; b1 = -(1 + c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
    }
    void setHighShelf (double sr, double f, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0), w = 2 * kPi * f / sr;
        const double c = std::cos (w), sn = std::sin (w), al = sn / 2 * std::sqrt (2.0);
        const double sA = 2 * std::sqrt (A) * al;
        const double a0 = (A + 1) - (A - 1) * c + sA;
        b0 = A * ((A + 1) + (A - 1) * c + sA) / a0;
        b1 = -2 * A * ((A - 1) + (A + 1) * c) / a0;
        b2 = A * ((A + 1) + (A - 1) * c - sA) / a0;
        a1 = 2 * ((A - 1) - (A + 1) * c) / a0;
        a2 = ((A + 1) - (A - 1) * c - sA) / a0;
    }
};

//==============================================================================
struct SectionParams
{
    float level = 0.0f;        // 0..1
    int octave = 0;            // -1, 0, +1
    float formantOffset = 0.f; // demi-tons
    int harmonySteps = 0;      // degrés de la gamme : 0 unisson, +2 tierce, +4 quinte, -2 tierce dessous...
};

struct GlobalParams
{
    int voicesPerSection = 6;  // 1..16
    float width = 0.8f;        // 0..1
    float loose = 0.4f;        // 0..1
    float detuneCents = 12.f;  // 0..40
    float airDb = 3.f;         // 0..12
    int key = 0;               // 0 = C ... 11 = B
    bool minor = false;
};

// Moteur complet : entrée mono -> chœur stéréo (sans réverbe)
class ChoirEngine
{
public:
    static constexpr int kSections = 3;      // 0 enfants, 1 femmes, 2 hommes
    static constexpr int kVariants = 3;      // 3 timbres par section
    static constexpr int kMaxVoices = 16;

    // Formants de base par section (demi-tons) et filtre passe-haut
    static constexpr float kBaseFormant[kSections] = { 5.0f, 3.0f, 0.0f };
    static constexpr float kHighPass[kSections]    = { 220.0f, 140.0f, 70.0f };

    void prepare (double sampleRate, int maxBlock)
    {
        sr = sampleRate;
        const int fftSize = sampleRate > 60000.0 ? 4096 : 2048;
        vocoder.prepare (sampleRate, fftSize, 4, kSections * kVariants);
        vocoder.onFrame = [this] (double f0) { onVocoderFrame (f0); };
        for (auto& h : harmonyShift) h = 0;

        variantBlock.assign ((size_t) kSections * kVariants, std::vector<float> ((size_t) std::max (64, maxBlock), 0.0f));

        int len = 1;
        while (len < (int) (sampleRate * 0.25)) len <<= 1;
        delayLen = len;
        delayMask = len - 1;
        delays.assign ((size_t) kSections * kVariants, std::vector<float> ((size_t) len, 0.0f));
        writePos = 0;

        for (int s = 0; s < kSections; ++s)
        {
            sectionGain[s] = 0.0f;
            for (int v = 0; v < kMaxVoices; ++v)
                initVoice (voices[s][v], s, v);
        }
        for (auto& a : air) { a.setHighShelf (sr, 7000.0, 0.0); a.reset(); }
        lastAir = -100.0f;
        lastHP = -1.0f;
        for (auto& h : choirHP) h.reset();
        updateParams();
    }

    int getLatency() const { return vocoder.getLatency(); }

    void setParams (const SectionParams (&sp)[kSections], const GlobalParams& gp)
    {
        for (int s = 0; s < kSections; ++s) sect[s] = sp[s];
        glob = gp;
        updateParams();
    }

    // in : mono, n échantillons ; outL/outR : chœur stéréo (écrasé)
    void process (const float* in, float* outL, float* outR, int n)
    {
        const int maxChunk = (int) variantBlock[0].size();
        for (int done = 0; done < n;)
        {
            const int len = std::min (maxChunk, n - done);
            processChunk (in + done, outL + done, outR + done, len);
            done += len;
        }
    }

private:
    void processChunk (const float* in, float* outL, float* outR, int n)
    {
        float* ptrs[kSections * kVariants];
        for (int i = 0; i < kSections * kVariants; ++i) ptrs[i] = variantBlock[(size_t) i].data();
        vocoder.process (in, ptrs, n);

        std::fill (outL, outL + n, 0.0f);
        std::fill (outR, outR + n, 0.0f);

        const float smooth = (float) (1.0 - std::exp (-1.0 / (0.05 * sr)));
        const int nVoices = std::clamp (glob.voicesPerSection, 1, kMaxVoices);
        const float maxSpreadMs = 4.0f + glob.loose * 55.0f;

        for (int i = 0; i < n; ++i)
        {
            const int wp = (writePos + i) & delayMask;
            for (int s = 0; s < kSections; ++s)
                for (int va = 0; va < kVariants; ++va)
                {
                    const int idx = s * kVariants + va;
                    delays[(size_t) idx][(size_t) wp] = variantBlock[(size_t) idx][(size_t) i];
                }
        }

        for (int s = 0; s < kSections; ++s)
        {
            // ~même niveau perçu que la voix d'entrée, quel que soit le nombre de voix
            const float targetSection = sect[s].level * 0.65f / std::pow ((float) nVoices, 0.7f);
            const bool sectionSilent = sect[s].level <= 0.0001f && sectionGain[s] < 1.0e-5f;

            for (int v = 0; v < kMaxVoices; ++v)
            {
                Voice& vo = voices[s][v];
                const float target = (v < nVoices) ? 1.0f : 0.0f;
                if (sectionSilent || (target == 0.0f && vo.active < 1.0e-5f))
                {
                    // on laisse quand même avancer les LFO
                    vo.ph1 += vo.inc1 * n; vo.ph2 += vo.inc2 * n; vo.phA += vo.incA * n;
                    vo.ph1 = std::fmod (vo.ph1, 2.0 * kPi); vo.ph2 = std::fmod (vo.ph2, 2.0 * kPi); vo.phA = std::fmod (vo.phA, 2.0 * kPi);
                    vo.active += (target - vo.active) * (1.0f - std::pow (1.0f - smooth, (float) n));
                    continue;
                }

                const auto& buf = delays[(size_t) (s * kVariants + vo.variant)];
                const float baseDelay = (float) ((1.5f + vo.timing * maxSpreadMs) * 0.001 * sr);

                // amplitude de modulation du retard pour obtenir ~detune cents
                const double r = std::pow (2.0, glob.detuneCents * vo.detuneScale / 1200.0) - 1.0;
                const double a1 = r * sr / (2.0 * kPi * vo.f1) * 0.5;
                const double a2 = r * sr / (2.0 * kPi * vo.f2) * 0.5;

                const float panL = std::cos ((float) (0.25 * kPi * (1.0 + vo.pan * glob.width)));
                const float panR = std::sin ((float) (0.25 * kPi * (1.0 + vo.pan * glob.width)));

                for (int i = 0; i < n; ++i)
                {
                    vo.active += (target - vo.active) * smooth;
                    sectionGainSmoothed (s, targetSection, smooth, v == 0);

                    const double mod = a1 * (1.0 + std::sin (vo.ph1)) + a2 * (1.0 + std::sin (vo.ph2));
                    vo.ph1 += vo.inc1; vo.ph2 += vo.inc2; vo.phA += vo.incA;
                    if (vo.ph1 > 2 * kPi) vo.ph1 -= 2 * kPi;
                    if (vo.ph2 > 2 * kPi) vo.ph2 -= 2 * kPi;
                    if (vo.phA > 2 * kPi) vo.phA -= 2 * kPi;

                    const double d = baseDelay + mod;
                    const double rp = (double) (writePos + i) - d;
                    const double fl = std::floor (rp);
                    const int i0 = ((int) (int64_t) fl) & delayMask;
                    const int i1 = (i0 + 1) & delayMask;
                    const float fr = (float) (rp - fl);
                    float x = buf[(size_t) i0] + (buf[(size_t) i1] - buf[(size_t) i0]) * fr;

                    // filtre passe-bas individuel (variété de timbre)
                    vo.lp += (x - vo.lp) * vo.lpCoef;
                    x = vo.lp;

                    const float g = vo.gain * (1.0f + 0.12f * (float) std::sin (vo.phA)) * vo.active * sectionGain[s];
                    outL[i] += x * g * panL;
                    outR[i] += x * g * panR;
                }
            }
        }

        // passe-haut (réglé sur la section active la plus grave) + "air"
        postFilter (outL, outR, n);

        writePos = (writePos + n) & delayMask;
    }

    struct Voice
    {
        int variant = 0;
        float timing = 0, pan = 0, gain = 1, detuneScale = 1, active = 0;
        double f1 = 0.3, f2 = 0.5, ph1 = 0, ph2 = 0, inc1 = 0, inc2 = 0, phA = 0, incA = 0;
        float lp = 0, lpCoef = 1;
    };

    void initVoice (Voice& v, int s, int idx)
    {
        Rng rng ((uint32_t) (0x9E3779B9u * (uint32_t) (s * 31 + idx + 7)));
        v.variant = idx % kVariants;
        v.timing = rng.next01();
        // pans répartis : alterne gauche/droite en s'élargissant
        const float spread = (float) ((idx / 2) + 1) / (float) (kMaxVoices / 2 + 1);
        v.pan = ((idx % 2) ? 1.0f : -1.0f) * std::min (1.0f, spread + rng.range (-0.08f, 0.08f));
        if (idx == 0) v.pan = rng.range (-0.15f, 0.15f);
        v.gain = rng.range (0.7f, 1.0f);
        v.detuneScale = rng.range (0.6f, 1.2f);
        v.f1 = rng.range (0.12f, 0.45f);
        v.f2 = rng.range (0.35f, 0.9f);
        v.ph1 = rng.range (0.0f, (float) (2 * kPi));
        v.ph2 = rng.range (0.0f, (float) (2 * kPi));
        v.phA = rng.range (0.0f, (float) (2 * kPi));
        v.inc1 = 2 * kPi * v.f1 / sr;
        v.inc2 = 2 * kPi * v.f2 / sr;
        v.incA = 2 * kPi * rng.range (0.08f, 0.3f) / sr;
        const float cutoff = rng.range (5000.0f, 14000.0f);
        v.lpCoef = (float) (1.0 - std::exp (-2.0 * kPi * cutoff / sr));
        v.lp = 0;
        v.active = 0;
    }

    void sectionGainSmoothed (int s, float target, float smooth, bool doUpdate)
    {
        if (doUpdate) sectionGain[s] += (target - sectionGain[s]) * smooth;
    }

    void postFilter (float* L, float* R, int n)
    {
        if (std::abs (glob.airDb - lastAir) > 0.01f)
        {
            for (auto& a : air) a.setHighShelf (sr, 7000.0, glob.airDb);
            lastAir = glob.airDb;
        }
        for (int i = 0; i < n; ++i)
        {
            L[i] = air[0].process (choirHP[0].process (L[i]));
            R[i] = air[1].process (choirHP[1].process (R[i]));
        }
    }

    // Décalage (en demi-tons) pour monter/descendre de "steps" degrés dans la gamme
    int diatonicShift (double f0, int steps) const
    {
        if (steps == 0) return 0;
        static constexpr int major[7] = { 0, 2, 4, 5, 7, 9, 11 };
        static constexpr int minorS[7] = { 0, 2, 3, 5, 7, 8, 10 };
        const int* sc = glob.minor ? minorS : major;

        const double midi = 69.0 + 12.0 * std::log2 (f0 / 440.0);
        const double rel = midi - glob.key;
        const int oct = (int) std::floor (rel / 12.0);
        const double inOct = rel - oct * 12.0;

        // degré de la gamme le plus proche
        int bestDeg = 0; double bestDist = 1e9;
        for (int d = 0; d <= 7; ++d)
        {
            const double note = d < 7 ? sc[d] : 12.0;
            if (std::abs (inOct - note) < bestDist) { bestDist = std::abs (inOct - note); bestDeg = d; }
        }
        const int baseAbs = oct * 7 + bestDeg;
        auto semis = [&] (int absDeg)
        {
            const int o = (int) std::floor (absDeg / 7.0);
            return sc[absDeg - o * 7] + 12 * o;
        };
        return semis (baseAbs + steps) - semis (baseAbs);
    }

    void onVocoderFrame (double f0)
    {
        const bool voiced = f0 > 60.0 && f0 < 1100.0;
        for (int s = 0; s < kSections; ++s)
        {
            if (voiced)
            {
                const int sh = diatonicShift (f0, sect[s].harmonySteps);
                // petite hystérésis : il faut 2 trames identiques pour changer de note
                if (sh == pendingShift[s]) harmonyShift[s] = sh;
                pendingShift[s] = sh;
            }
            applySectionPitch (s);
        }
    }

    void applySectionPitch (int s)
    {
        static constexpr double fOffs[kVariants] = { -0.55, 0.0, 0.55 };
        static constexpr double cOffs[kVariants] = { -7.0, 0.0, 6.0 };
        const double pitch = std::pow (2.0, (double) sect[s].octave + (sect[s].harmonySteps != 0 ? harmonyShift[s] : 0) / 12.0);
        for (int va = 0; va < kVariants; ++va)
        {
            const double fSemis = kBaseFormant[s] + sect[s].formantOffset + fOffs[va];
            vocoder.setOutput (s * kVariants + va,
                               pitch * std::pow (2.0, cOffs[va] / 1200.0),
                               std::pow (2.0, fSemis / 12.0));
            vocoder.setOutputActive (s * kVariants + va, sect[s].level > 0.0001f);
        }
    }

    void updateParams()
    {
        float lowestHP = 20000.0f;
        for (int s = 0; s < kSections; ++s)
        {
            applySectionPitch (s);
            if (sect[s].level > 0.0001f)
                lowestHP = std::min (lowestHP, kHighPass[s] * (sect[s].octave < 0 ? 0.6f : 1.0f));
        }
        if (lowestHP > 10000.0f) lowestHP = 80.0f;
        if (std::abs (lowestHP - lastHP) > 0.5f)
        {
            for (auto& h : choirHP) h.setHighPass (sr, lowestHP);
            lastHP = lowestHP;
        }
    }

    int harmonyShift[kSections] {}, pendingShift[kSections] {};

    double sr = 48000.0;
    VocoderBank vocoder;
    std::vector<std::vector<float>> variantBlock, delays;
    int delayLen = 0, delayMask = 0, writePos = 0;
    Voice voices[kSections][kMaxVoices];
    float sectionGain[kSections] {};
    SectionParams sect[kSections];
    GlobalParams glob;
    Biquad choirHP[2], air[2];
    float lastAir = -100.0f, lastHP = -1.0f;
};

} // namespace choir
