// HOMIES — chaîne de mix vocal temps réel (C++ pur, sans JUCE)
// Tune -> Shift -> EQ -> De-esser -> FET -> Opto -> Drive -> Lo-fi -> Doubler -> Slap/Delay (+ duck)
// La réverbe est ajoutée côté plugin (juce::dsp::Reverb).
#pragma once

#include "ChoirDSP.h"

namespace homies
{
using choir::kPi;
using choir::Biquad;

//==============================================================================
struct ChainParams
{
    // TUNE
    float tuneAmount = 0.0f;   // 0..1
    float tuneSpeedMs = 40.0f; // 0..400 (0 = robot)
    int key = 0; bool minor = false;
    // SHIFT
    float shiftSemis = 0.0f;   // -12..+12
    float formantSemis = 0.0f; // -6..+6
    float shiftMix = 1.0f;     // 0..1 (part du signal décalé)
    // EQ
    float lowCutHz = 80.0f;    // 20..600
    float mudDb = 0.0f;        // bell 300 Hz
    float presenceDb = 0.0f;   // bell 3.5 kHz
    float airDb = 0.0f;        // shelf 11 kHz
    float highCutHz = 20000.0f;// 1500..20000
    // DYNAMIQUE
    float deess = 0.0f;        // 0..1
    float fet = 0.0f;          // 0..1 (type 1176)
    float opto = 0.0f;         // 0..1 (type LA-2A)
    // COULEUR
    float drive = 0.0f;        // 0..1
    float lofi = 0.0f;         // 0..1 (réduction d'échantillonnage / bits)
    // ESPACE
    float doubler = 0.0f;      // 0..1
    float width = 0.5f;        // 0..1
    float slap = 0.0f;         // 0..1 (slapback ~ 95 ms)
    float delayMix = 0.0f;     // 0..1
    float delayBeats = 0.5f;   // en noires (0.25 = 1/16, 0.5 = 1/8, 0.75 = 1/8 pointée, 1 = 1/4)
    float delayFeedback = 0.3f;// 0..0.9
    float duck = 0.0f;         // 0..1 (les effets s'effacent quand la voix chante)
    double bpm = 120.0;
};

//==============================================================================
// Compresseur feed-forward simple, détection RMS-ish
class Compressor
{
public:
    void prepare (double sr) { fs = sr; env = 0.0f; gr = 1.0f; slowEnv = 0.0f; }
    void set (float thresholdDb, float ratio, float attackMs, float releaseMs, bool programRelease)
    {
        thr = thresholdDb; rat = ratio; prog = programRelease;
        att = (float) std::exp (-1.0 / (attackMs * 0.001 * fs));
        rel = (float) std::exp (-1.0 / (releaseMs * 0.001 * fs));
        relSlow = (float) std::exp (-1.0 / (1.5 * fs));
    }
    float process (float x)
    {
        const float a = std::abs (x);
        env = a > env ? att * env + (1 - att) * a : rel * env + (1 - rel) * a;
        const float db = 20.0f * std::log10 (env + 1e-9f);
        float targetDb = 0.0f;
        if (db > thr) targetDb = (thr + (db - thr) / rat) - db;
        float target = std::pow (10.0f, targetDb / 20.0f);
        if (prog)
        {
            // libération "opto" : rapide au début, lente quand la compression a duré
            slowEnv = target < slowEnv ? target : relSlow * slowEnv + (1 - relSlow) * target;
            target = 0.5f * (target + slowEnv);
        }
        gr = target;
        return x * gr;
    }
    float getGainReduction() const { return gr; }
private:
    double fs = 48000.0;
    float thr = 0, rat = 1, att = 0, rel = 0, relSlow = 0, env = 0, gr = 1, slowEnv = 1;
    bool prog = false;
};

//==============================================================================
class VocalChain
{
public:
    void prepare (double sampleRate, int maxBlock)
    {
        sr = sampleRate;
        const int fftSize = sampleRate > 60000.0 ? 4096 : 2048;
        vocoder.prepare (sampleRate, fftSize, 4, 1);
        vocoder.onFrame = [this] (double f0) { onFrame (f0); };
        latency = vocoder.getLatency();
        frameSec = (fftSize / 4) / sampleRate;

        tmpIn.assign ((size_t) std::max (64, maxBlock), 0.0f);
        tmpShift.assign ((size_t) std::max (64, maxBlock), 0.0f);
        dryDelay.assign ((size_t) latency + 1, 0.0f);
        dryPos = 0;

        for (auto* b : { &hp1, &hp2, &mud, &pres, &air, &lp1, &lp2, &deessBand })
            b->reset();
        fetC.prepare (sr); optoC.prepare (sr);
        deessEnv = 0; deessGain = 1;

        int len = 1; while (len < (int) (sr * 2.5)) len <<= 1;
        dlMask = len - 1;
        dlL.assign ((size_t) len, 0.0f); dlR.assign ((size_t) len, 0.0f);
        dbl.assign ((size_t) 4096, 0.0f); dblMask = 4095;
        wp = 0; dblW = 0;
        dPh1 = 0; dPh2 = 1.3;
        fbLpL = fbLpR = 0;
        duckEnv = 0;
        crushHold = 0; crushCount = 0;
        vocMix = 0.0f;
        corrSemis = 0.0;
        lastSig = {};
        updateFilters (true);
    }

    int getLatency() const { return latency; }

    void setParams (const ChainParams& p)
    {
        prm = p;
        updateFilters (false);
    }

    // in : mono ; outL/outR : stéréo traité ; sendL/sendR : envoi réverbe (après duck)
    void process (const float* in, float* outL, float* outR, float* sendL, float* sendR, int n)
    {
        const int maxChunk = (int) tmpIn.size();
        for (int done = 0; done < n;)
        {
            const int len = std::min (maxChunk, n - done);
            processChunk (in + done, outL + done, outR + done, sendL + done, sendR + done, len);
            done += len;
        }
    }

private:
    bool needsVocoder() const
    {
        return prm.tuneAmount > 0.001f || std::abs (prm.shiftSemis) > 0.01f || std::abs (prm.formantSemis) > 0.01f;
    }

    void onFrame (double f0)
    {
        // correction de justesse vers la note la plus proche de la gamme
        if (f0 > 60.0 && f0 < 1200.0 && prm.tuneAmount > 0.001f)
        {
            static constexpr int major[7] = { 0, 2, 4, 5, 7, 9, 11 };
            static constexpr int minorS[7] = { 0, 2, 3, 5, 7, 8, 10 };
            const int* sc = prm.minor ? minorS : major;
            const double midi = 69.0 + 12.0 * std::log2 (f0 / 440.0);
            const double rel = midi - prm.key;
            const double oct = std::floor (rel / 12.0);
            const double inOct = rel - oct * 12.0;
            double best = 0, bestD = 1e9;
            for (int d = 0; d <= 7; ++d)
            {
                const double note = d < 7 ? sc[d] : 12.0;
                if (std::abs (inOct - note) < bestD) { bestD = std::abs (inOct - note); best = note; }
            }
            const double target = (best - inOct) * prm.tuneAmount;
            const double alpha = prm.tuneSpeedMs < 1.0f ? 1.0 : 1.0 - std::exp (-frameSec / (prm.tuneSpeedMs * 0.001));
            corrSemis += (target - corrSemis) * alpha;
        }
        else
        {
            corrSemis *= 0.9;
        }
        vocoder.setOutput (0, std::pow (2.0, (corrSemis + prm.shiftSemis) / 12.0), std::pow (2.0, prm.formantSemis / 12.0));
    }

    struct FilterSig
    {
        float lc = -1, mud = -99, pres = -99, air = -99, hc = -1, deess = -1;
        bool operator!= (const FilterSig& o) const
        {
            return lc != o.lc || mud != o.mud || pres != o.pres || air != o.air || hc != o.hc || deess != o.deess;
        }
    };

    void updateFilters (bool force)
    {
        FilterSig s { prm.lowCutHz, prm.mudDb, prm.presenceDb, prm.airDb, prm.highCutHz, prm.deess };
        if (! force && ! (s != lastSig)) return;
        lastSig = s;
        hp1.setHighPass (sr, prm.lowCutHz, 0.54); hp2.setHighPass (sr, prm.lowCutHz, 1.31);
        setPeak (mud, 300.0, 1.0, prm.mudDb);
        setPeak (pres, 3500.0, 0.9, prm.presenceDb);
        air.setHighShelf (sr, 11000.0, prm.airDb);
        const double hc = std::min ((double) prm.highCutHz, sr * 0.45);
        setLowPass (lp1, hc, 0.54); setLowPass (lp2, hc, 1.31);
        deessBand.setHighPass (sr, 5500.0, 0.707);

        // compresseurs : "quantité" -> seuil + ratio
        fetC.set (-6.0f - 30.0f * prm.fet, 4.0f + 8.0f * prm.fet, 0.8f, 70.0f, false);
        optoC.set (-6.0f - 24.0f * prm.opto, 3.0f, 10.0f, 120.0f, true);
    }

    void setPeak (Biquad& b, double f, double q, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0), w = 2 * kPi * f / sr, al = std::sin (w) / (2 * q), c = std::cos (w);
        const double a0 = 1 + al / A;
        b.b0 = (1 + al * A) / a0; b.b1 = -2 * c / a0; b.b2 = (1 - al * A) / a0;
        b.a1 = -2 * c / a0; b.a2 = (1 - al / A) / a0;
    }
    void setLowPass (Biquad& b, double f, double q)
    {
        const double w = 2 * kPi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q), a0 = 1 + al;
        b.b0 = (1 - c) / 2 / a0; b.b1 = (1 - c) / a0; b.b2 = b.b0; b.a1 = -2 * c / a0; b.a2 = (1 - al) / a0;
    }

    void processChunk (const float* in, float* outL, float* outR, float* sendL, float* sendR, int n)
    {
        // ---- 1. hauteur : vocodeur (tune / shift / formant) ou signal direct retardé
        std::copy (in, in + n, tmpIn.begin());
        float* outs[1] = { tmpShift.data() };
        vocoder.process (tmpIn.data(), outs, n);

        const float vocTarget = needsVocoder() ? 1.0f : 0.0f;
        const float xf = (float) (1.0 - std::exp (-1.0 / (0.03 * sr)));

        const double delaySamples = std::clamp (prm.delayBeats * 60.0 / std::max (40.0, prm.bpm) * sr, 1.0, (double) dlMask - 1);
        const int slapSamples = (int) (0.095 * sr);
        const float fbLpCoef = (float) (1.0 - std::exp (-2.0 * kPi * 4500.0 / sr));
        const float duckAtt = (float) std::exp (-1.0 / (0.005 * sr)), duckRel = (float) std::exp (-1.0 / (0.25 * sr));
        const float deAtt = (float) std::exp (-1.0 / (0.001 * sr)), deRel = (float) std::exp (-1.0 / (0.06 * sr));
        const float driveAmt = 1.0f + prm.drive * 14.0f;
        const float driveNorm = 1.0f / std::tanh (driveAmt * 0.5f);
        const int crushStep = 1 + (int) (prm.lofi * prm.lofi * 7.0f);
        const float bits = 16.0f - prm.lofi * 10.0f, q = std::pow (2.0f, bits - 1.0f);
        const double dInc1 = 2 * kPi * 0.31 / sr, dInc2 = 2 * kPi * 0.43 / sr;

        for (int i = 0; i < n; ++i)
        {
            const float dry = dryDelay[(size_t) dryPos];
            dryDelay[(size_t) dryPos] = in[i];
            dryPos = (dryPos + 1) % (int) dryDelay.size();

            vocMix += (vocTarget - vocMix) * xf;
            const float shifted = tmpShift[(size_t) i];
            const float sh = dry + (shifted - dry) * prm.shiftMix;  // mélange shift / direct
            float x = dry + (sh - dry) * vocMix;

            // ---- 2. EQ
            x = hp2.process (hp1.process (x));
            x = mud.process (x);
            x = pres.process (x);
            x = air.process (x);
            if (prm.highCutHz < 19500.0f) x = lp2.process (lp1.process (x));

            // ---- 3. de-esser (atténue l'aigu quand la bande 5.5k+ domine)
            {
                const float hi = deessBand.process (x);
                const float a = std::abs (hi);
                deessEnv = a > deessEnv ? deAtt * deessEnv + (1 - deAtt) * a : deRel * deessEnv + (1 - deRel) * a;
                const float thr = 0.08f * (1.0f - 0.85f * prm.deess);
                float g = 1.0f;
                if (prm.deess > 0.001f && deessEnv > thr) g = std::pow (thr / deessEnv, 0.7f);
                x = (x - hi) + hi * g;
            }

            // ---- 4. compresseurs
            if (prm.fet > 0.001f)  x = fetC.process (x) * (1.0f + prm.fet * 1.6f);
            if (prm.opto > 0.001f) x = optoC.process (x) * (1.0f + prm.opto * 1.3f);

            // ---- 5. saturation
            if (prm.drive > 0.001f)
            {
                const float s = std::tanh (x * driveAmt * 0.5f) * driveNorm * 0.5f;
                x = x + (s - x) * std::min (1.0f, prm.drive * 1.5f);
            }

            // ---- 6. lo-fi (échantillonnage + bits réduits)
            if (prm.lofi > 0.001f)
            {
                if (crushCount++ % crushStep == 0) crushHold = std::round (x * q) / q;
                x = x + (crushHold - x) * std::min (1.0f, prm.lofi * 1.5f);
            }

            // ---- 7. doubler (deux copies légèrement décalées gauche/droite)
            dbl[(size_t) dblW] = x;
            float L = x, R = x;
            if (prm.doubler > 0.001f)
            {
                dPh1 += dInc1; dPh2 += dInc2;
                const double d1 = (0.014 + 0.0015 * std::sin (dPh1)) * sr;
                const double d2 = (0.021 + 0.0015 * std::sin (dPh2)) * sr;
                const float c1 = readFrac (dbl, dblMask, dblW - d1);
                const float c2 = readFrac (dbl, dblMask, dblW - d2);
                L += c1 * prm.doubler * 0.8f;
                R += c2 * prm.doubler * 0.8f;
            }
            dblW = (dblW + 1) & dblMask;

            // largeur
            {
                const float mid = 0.5f * (L + R), side = 0.5f * (L - R) * (prm.width * 2.0f);
                L = mid + side; R = mid - side;
            }

            // ---- 8. duck + slap + delay
            const float lvl = std::abs (x);
            duckEnv = lvl > duckEnv ? duckAtt * duckEnv + (1 - duckAtt) * lvl : duckRel * duckEnv + (1 - duckRel) * lvl;
            const float duckG = 1.0f / (1.0f + prm.duck * 30.0f * duckEnv);

            float eL = 0, eR = 0;
            if (prm.slap > 0.001f)
            {
                const float s = dlL[(size_t) ((wp - slapSamples) & dlMask)];
                eL += s * prm.slap * 0.7f; eR += s * prm.slap * 0.5f;
            }
            const float dL = readFrac (dlL, dlMask, wp - delaySamples);
            const float dR = readFrac (dlR, dlMask, wp - delaySamples * 1.5);   // décalé : ping-pong doux
            fbLpL += (dL - fbLpL) * fbLpCoef; fbLpR += (dR - fbLpR) * fbLpCoef;
            const float mono = 0.5f * (L + R);
            dlL[(size_t) wp] = mono + fbLpR * prm.delayFeedback;  // croisé
            dlR[(size_t) wp] = fbLpL * prm.delayFeedback;
            wp = (wp + 1) & dlMask;
            eL += fbLpL * prm.delayMix; eR += (fbLpR + 0.4f * fbLpL) * prm.delayMix;

            eL *= duckG; eR *= duckG;
            outL[i] = L + eL;
            outR[i] = R + eR;
            sendL[i] = (L + eL) * duckG;
            sendR[i] = (R + eR) * duckG;
        }
    }

    static float readFrac (const std::vector<float>& b, int mask, double pos)
    {
        const double fl = std::floor (pos);
        const int i0 = ((int) (int64_t) fl) & mask, i1 = (i0 + 1) & mask;
        const float fr = (float) (pos - fl);
        return b[(size_t) i0] + (b[(size_t) i1] - b[(size_t) i0]) * fr;
    }

    double sr = 48000.0, frameSec = 0.01, corrSemis = 0.0;
    choir::VocoderBank vocoder;
    int latency = 1536, dryPos = 0;
    std::vector<float> tmpIn, tmpShift, dryDelay, dlL, dlR, dbl;
    int dlMask = 0, wp = 0, dblMask = 4095, dblW = 0;
    double dPh1 = 0, dPh2 = 0;
    float vocMix = 0, fbLpL = 0, fbLpR = 0, duckEnv = 0, deessEnv = 0, deessGain = 1, crushHold = 0;
    int crushCount = 0;
    Biquad hp1, hp2, mud, pres, air, lp1, lp2, deessBand;
    Compressor fetC, optoC;
    ChainParams prm;
    FilterSig lastSig;
};

} // namespace homies
