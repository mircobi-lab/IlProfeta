#include "Synth.h"
#include <algorithm>
#include <cmath>

namespace ilprofeta
{
namespace
{
constexpr float pi = 3.14159265358979f;

// correzione polyBLEP per i salti prevedibili della forma d'onda
inline float blep (double t, double dt)
{
    if (t < dt) { const double x = t / dt; return (float) (x + x - x * x - 1.0); }
    if (t > 1.0 - dt) { const double x = (t - 1.0) / dt; return (float) (x * x + x + x + 1.0); }
    return 0.f;
}
inline double wrap (double x) { return x - std::floor (x); }
float envTime (float v, float minS, float maxS) { return minS * std::pow (maxS / minS, v); }
}

float Synth::Env::tick (float a, float d, float s, float r, double rate)
{
    switch (stage)
    {
        // attacco: carica verso un valore oltre 1, come il condensatore di un inviluppo analogico
        case 1: value += (1.3f - value) * (1.f - std::exp (-1.f / (a * (float) rate) * 1.2f));
                if (value >= 1.f) { value = 1.f; stage = 2; } break;
        case 2: value += (s - value) * (1.f - std::exp (-1.f / (d * (float) rate) * 2.3f)); break;
        case 3: value += (0.f - value) * (1.f - std::exp (-1.f / (r * (float) rate) * 2.3f));
                if (value < 1e-5f) { value = 0; stage = 0; } break;
        default: break;
    }
    return value;
}

void Synth::prepare (double rate) { sr = rate; panic(); }

void Synth::panic()
{
    for (auto& x : v) x = Voice {};
    held.clear(); sustained.clear();
    sustainDown = false; bend = 0; wheel = 0; noiseLp = 0;
}

int Synth::activeVoices() const
{
    int n = 0;
    for (auto& x : v) if (x.aenv.stage != 0) ++n;
    return n;
}

std::array<bool, Synth::maxVoices> Synth::voiceOn() const
{
    std::array<bool, maxVoices> a {};
    for (int i = 0; i < maxVoices; ++i) a[(size_t) i] = v[(size_t) i].aenv.stage != 0 && v[(size_t) i].gate;
    return a;
}

// ---------------------------------------------------------------- tastiera
Synth::Voice* Synth::pickVoice (int note)
{
    const int nv = std::clamp (prm.voices, 1, maxVoices);
    Voice* best = nullptr;
    for (int i = 0; i < nv; ++i) if (v[(size_t) i].note == note && v[(size_t) i].aenv.stage != 0) return &v[(size_t) i];
    for (int i = 0; i < nv; ++i) if (v[(size_t) i].aenv.stage == 0 && (! best || v[(size_t) i].age < best->age)) best = &v[(size_t) i];
    if (best) return best;
    for (int i = 0; i < nv; ++i) if (! v[(size_t) i].gate && (! best || v[(size_t) i].age < best->age)) best = &v[(size_t) i];
    if (best) return best;
    best = &v[0];
    for (int i = 0; i < nv; ++i) if (v[(size_t) i].age < best->age) best = &v[(size_t) i];
    return best;
}

void Synth::startVoice (Voice& x, int note, int vel, bool legato)
{
    const bool idle = x.aenv.stage == 0;
    x.note = note; x.gate = true; x.vel = vel / 127.f; x.age = ++counter;
    x.target = (float) note;
    if (idle || prm.glide < 0.001f) x.pitch = (float) note;
    if (! legato) { x.fenv.stage = 1; x.aenv.stage = 1; }
    if (idle)
    {
        x.fenv.value = x.aenv.value = 0; x.s = {}; x.prevA = 0;
        x.phA = uni (rng) * .5 + .5; x.phB = uni (rng) * .5 + .5;
        const float vt = prm.vintage;
        x.detuneA = uni (rng) * .08f * vt; x.detuneB = uni (rng) * .08f * vt;     // fino a 8 centesimi
        x.cutOffset = uni (rng) * .25f * vt;                                       // fino a un quarto d'ottava
        x.envScale = 1.f + uni (rng) * .15f * vt;
        // condensatori e resistenze fuori valore: ogni voce ha i suoi piccoli difetti
        const float tl = prm.tolerance;
        x.sawCurveA = uni (rng) * .12f * tl; x.sawCurveB = uni (rng) * .12f * tl;     // rampa non perfettamente lineare
        x.pwOffA = uni (rng) * .03f * tl; x.pwOffB = uni (rng) * .03f * tl;            // impulso non perfettamente al 50%
        x.syncReset = (.5f + .5f * uni (rng)) * .05f * tl;                             // il condensatore non si scarica del tutto
        x.trackA = uni (rng) * .04f * tl; x.trackB = uni (rng) * .04f * tl;            // fino a 4 centesimi per ottava di errore
    }
}

void Synth::noteOn (int note, int velocity)
{
    held.erase (std::remove (held.begin(), held.end(), note), held.end());
    held.push_back (note);
    sustained.erase (std::remove (sustained.begin(), sustained.end(), note), sustained.end());
    if (prm.unison)
    {
        // tutte le voci sulla stessa nota, l'ultima premuta comanda
        const int nv = std::clamp (prm.voices, 1, maxVoices);
        for (int i = 0; i < nv; ++i) startVoice (v[(size_t) i], note, velocity, false);
        return;
    }
    startVoice (*pickVoice (note), note, velocity, false);
}

void Synth::releaseNote (int note)
{
    for (auto& x : v)
        if (x.note == note && x.gate)
        {
            x.gate = false;
            if (x.fenv.stage) x.fenv.stage = 3;
            if (x.aenv.stage) x.aenv.stage = 3;
        }
}

void Synth::noteOff (int note)
{
    held.erase (std::remove (held.begin(), held.end(), note), held.end());
    if (prm.unison)
    {
        if (! held.empty())
        {
            // torna alla nota ancora premuta senza ripartire con gli inviluppi
            const int nv = std::clamp (prm.voices, 1, maxVoices);
            for (int i = 0; i < nv; ++i) if (v[(size_t) i].note == note) { v[(size_t) i].note = held.back(); v[(size_t) i].target = (float) held.back(); }
            return;
        }
        if (sustainDown) { sustained.push_back (note); return; }
        releaseNote (note);
        return;
    }
    if (sustainDown) { sustained.push_back (note); return; }
    releaseNote (note);
}

void Synth::sustain (bool down)
{
    sustainDown = down;
    if (! down)
    {
        for (int n : sustained) if (std::find (held.begin(), held.end(), n) == held.end()) releaseNote (n);
        sustained.clear();
    }
}

// ---------------------------------------------------------------- una voce
float Synth::renderVoice (Voice& x, float lfoMod, float noise, float wheelAmt, float wheelSrc)
{
    const auto& p = prm;
    const float rel = p.release ? 1.f : 0.f;
    const float fe = x.fenv.tick (envTime (p.fA, .001f, 10.f) * x.envScale, envTime (p.fD, .002f, 12.f) * x.envScale, p.fS,
                                  rel > 0 ? envTime (p.fR, .002f, 12.f) * x.envScale : .004f, sr);
    const float ae = x.aenv.tick (envTime (p.aA, .001f, 10.f) * x.envScale, envTime (p.aD, .002f, 12.f) * x.envScale, p.aS,
                                  rel > 0 ? envTime (p.aR, .002f, 12.f) * x.envScale : .004f, sr);
    if (x.aenv.stage == 0) { x.note = -1; x.gate = false; return 0.f; }

    // glide
    if (p.glide > 0.001f) x.pitch += (x.target - x.pitch) * (1.f - std::exp (-1.f / (envTime (p.glide, .005f, 3.f) * (float) sr)));
    else x.pitch = x.target;
    x.drift += (x.driftTarget - x.drift) * .00002f;

    const float wm = wheelSrc * wheelAmt;
    const float base = x.pitch - 69.f + p.tune + bend * p.bendRange + x.drift;
    // POLY-MOD: inviluppo del filtro e VCO B (del campione precedente) verso A e filtro
    const float pmEnvAmt = p.pmEnv * p.pmEnv, pmBAmt = p.pmOscB * p.pmOscB;
    const float pm = fe * pmEnvAmt + x.outB * pmBAmt;

    // ---- VCO B: polyBLEP classico
    const float tl = p.tolerance;
    float semB = (p.kbdB ? base : 60.f - 69.f + p.tune) + p.freqB + p.fineB + x.detuneB + (p.wmFreqB ? wm * 12.f : 0.f)
                 + x.trackB * (x.pitch - 60.f) / 12.f + uni (rng) * .004f * tl;
    double hzB = 440.0 * std::pow (2.0, semB / 12.0);
    if (p.lowFreqB) hzB /= 256.0;                                  // modo bassa frequenza: B diventa un LFO per voce
    const double dtB = std::clamp (hzB / sr, 1e-7, .45);
    x.phB += dtB;
    bool wrapB = false;
    if (x.phB >= 1.0) { x.phB -= 1.0; wrapB = true; }
    const double tB = x.phB;
    float ob = 0;
    if (p.sawB) ob += (float) (2.0 * tB - 1.0) + x.sawCurveB * (float) (4.0 * tB * (1.0 - tB) - 2.0 / 3.0) - blep (tB, dtB);
    if (p.triB) ob += (float) (tB < .5 ? 4 * tB - 1 : 3 - 4 * tB);
    if (p.pulseB)
    {
        const float pwT = std::clamp (.02f + .96f * p.pwB + x.pwOffB + (p.wmPwB ? wm * .4f : 0.f), .02f, .98f);
        x.pwSmB += (pwT - x.pwSmB) * .01f;
        float sq = tB < x.pwSmB ? 1.f : -1.f;
        sq += blep (tB, dtB);
        sq -= blep (wrap (tB - x.pwSmB + 1.0), dtB);
        ob += sq;
    }
    x.outB = ob;

    // ---- VCO A: salti corretti a posteriori (un campione di ritardo), cosi' anche il sync resta pulito
    float semA = base + p.freqA + x.detuneA + (p.pmFreqA ? pm * 48.f : 0.f) + (p.wmFreqA ? wm * 12.f : 0.f)
                 + x.trackA * (x.pitch - 60.f) / 12.f + uni (rng) * .004f * tl
                 + x.outB * .03f * tl;                          // un filo di B che passa nella frequenza di A
    const double hzA = 440.0 * std::pow (2.0, semA / 12.0);
    const double dtA = std::clamp (hzA / sr, 1e-6, .45);
    float pwT;
    {
        float target = .02f + .96f * p.pwA + x.pwOffA;
        if (p.pmPwA) target += pm * .45f;
        if (p.wmPwA) target += wm * .4f;
        target = std::clamp (target, .02f, .98f);
        x.pwSmA += (target - x.pwSmA) * .01f;
        pwT = x.pwSmA;
    }
    const float gSaw = p.sawA ? 1.f : 0.f, gPul = p.pulseA ? 1.f : 0.f;
    float corrPrev = 0, corrCur = 0;
    auto event = [&] (float jump, double since)                  // salto "jump" avvenuto "since" campioni fa
    {
        const float s = (float) std::clamp (since, 0.0, 1.0);
        corrPrev += jump * .5f * s * s;
        corrCur -= jump * .5f * (1.f - s) * (1.f - s);
    };
    const double old = x.phA;
    double ph = old + dtA;
    if (p.sync && wrapB)
    {
        // sync imperfetto: il reset arriva con un filo di ritardo variabile e non riporta la fase proprio a zero
        const double since = std::clamp (tB / dtB - (.5 + .5 * uni (rng)) * .3 * tl, 0.0, .999);
        double pre = old + (1.0 - since) * dtA;
        if (pre >= 1.0) pre -= 1.0;
        const double reset = std::clamp ((double) x.syncReset + uni (rng) * .01 * tl, 0.0, .2);
        const float sawBefore = (float) (2.0 * pre - 1.0), pulBefore = pre < pwT ? 1.f : -1.f;
        const float sawAfter = (float) (2.0 * reset - 1.0);
        event (gSaw * (sawAfter - sawBefore) + gPul * (1.f - pulBefore), since);
        ph = reset + since * dtA;
        if (ph >= pwT) event (gPul * -2.f, (ph - pwT) / dtA);
    }
    else
    {
        if (old < pwT && ph >= pwT) event (gPul * -2.f, (ph - pwT) / dtA);
        if (ph >= 1.0)
        {
            ph -= 1.0;
            event (gSaw * -2.f + gPul * 2.f, ph / dtA);
            if (ph >= pwT) event (gPul * -2.f, (ph - pwT) / dtA);
        }
    }
    x.phA = ph;
    const float naiveA = gSaw * ((float) (2.0 * ph - 1.0) + x.sawCurveA * (float) (4.0 * ph * (1.0 - ph) - 2.0 / 3.0)) + gPul * (ph < pwT ? 1.f : -1.f);
    const float oa = x.prevA + corrPrev;
    x.prevA = naiveA + corrCur;

    // ---- MIXER
    float sig = oa * p.mixA * p.mixA + ob * p.mixB * p.mixB * .9f + noise * p.mixNoise * p.mixNoise * 1.2f
                + (oa + ob) * .006f * tl;                       // perdita tra i canali del mixer, anche a manopola chiusa

    // ---- FILTRO a 4 poli
    const float velF = 1.f - p.velFilter * (1.f - x.vel);
    const float kb = p.kbd == 2 ? 1.f : p.kbd == 1 ? .5f : 0.f;
    float octs = p.cutoff * 10.4f + fe * p.envAmt * 7.5f * velF + (x.pitch - 60.f) / 12.f * kb + x.cutOffset
                 + (p.pmFilter ? pm * 6.f : 0.f) + (p.wmFilter ? wm * 3.f : 0.f);
    const float fc = std::clamp (18.f * std::pow (2.f, octs), 12.f, (float) sr * .42f);
    const float g = std::tan (pi * fc / (float) sr), G = g / (1 + g);
    const bool typeA = p.filterType == 0;
    // tipo A: risonanza piu' morbida e saturazione su ogni stadio; tipo B: piu' pulito, bassi che calano con la risonanza
    const float k = p.res * p.res * (typeA ? 4.3f : 4.7f);
    const float S = (G * G * G * x.s[0] + G * G * x.s[1] + G * x.s[2] + x.s[3]) / (1 + g);
    float u = (sig * (1.f + (typeA ? .55f : .25f) * k) - k * S) / (1 + k * G * G * G * G);
    u = std::tanh (u * (typeA ? .9f : .7f)) * (typeA ? 1.15f : 1.4f);
    float y = u;
    for (auto& st : x.s)
    {
        const float in = typeA ? std::tanh (y) : y;
        const float vv = (in - st) * G, lp = vv + st;
        st = lp + vv; y = lp;
    }
    (void) lfoMod;
    const float velA = 1.f - p.velAmp * (1.f - x.vel);
    return y * ae * velA;
}

// ---------------------------------------------------------------- blocco audio
void Synth::render (float* left, float* right, int n)
{
    const auto& p = prm;
    const float lfoHz = .05f * std::pow (500.f, p.lfoRate);
    const int nv = std::clamp (p.voices, 1, maxVoices);
    const float voiceGain = .4f * std::sqrt (5.f / (float) nv);
    const float wheelAmt = std::clamp (p.lfoInitial + wheel, 0.f, 1.f);
    const float wheelCurve = wheelAmt * wheelAmt;
    for (int k = 0; k < nv; ++k)
    {
        auto& x = v[(size_t) k];
        if (std::abs (x.drift - x.driftTarget) < .002f) x.driftTarget = uni (rng) * .06f * p.vintage;
        // voci sparse nello stereo, alternate destra e sinistra
        x.pan = p.spread * ((k % 2) ? 1.f : -1.f) * (.4f + .6f * (float) (k / 2) / (float) std::max (1, (nv - 1) / 2));
    }
    for (int i = 0; i < n; ++i)
    {
        lfoPhase += lfoHz / sr;
        if (lfoPhase >= 1) lfoPhase -= 1;
        const float t = (float) lfoPhase;
        float lfo = 0; int count = 0;
        if (p.lfoSaw) { lfo += 2.f * t - 1.f; ++count; }
        if (p.lfoTri) { lfo += t < .5f ? 4.f * t - 1.f : 3.f - 4.f * t; ++count; }
        if (p.lfoSquare) { lfo += t < .5f ? 1.f : -1.f; ++count; }
        lfoOut = count ? lfo / (float) count : 0.f;
        const float noise = uni (rng);
        noiseLp += (noise - noiseLp) * .2f;
        const float wheelSrc = (1.f - p.wmMix) * lfoOut + p.wmMix * noiseLp * 2.f;

        float l = 0, r = 0;
        for (int k = 0; k < nv; ++k)
        {
            auto& x = v[(size_t) k];
            if (x.aenv.stage == 0) continue;
            const float s = renderVoice (x, lfoOut, noise, wheelCurve, wheelSrc);
            const float a = (x.pan + 1.f) * .785398f;
            l += s * std::cos (a) * 1.41421f; r += s * std::sin (a) * 1.41421f;
        }
        const float vol = p.volume * p.volume * 1.4f * voiceGain;
        left[i] = std::tanh (l * vol);
        right[i] = std::tanh (r * vol);
    }
}
}
