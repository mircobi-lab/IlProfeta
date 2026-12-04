// MBStudio91 IlProfeta - polifonico a cinque voci con due oscillatori per voce e Poly-Mod.
// Motore scritto da zero, senza JUCE: VCO A e B con sync, mixer con rumore, filtro passa basso a 4 poli
// in due caratteri, due ADSR, Poly-Mod, LFO a tre forme d'onda, Wheel-Mod, glide, unison, carattere "vintage".
#pragma once
#include <array>
#include <cstdint>
#include <random>
#include <vector>

namespace ilprofeta
{
struct Params
{
    // POLY-MOD: sorgenti inviluppo del filtro e VCO B, destinazioni frequenza A, larghezza A, filtro
    float pmEnv = 0, pmOscB = 0; bool pmFreqA = false, pmPwA = false, pmFilter = false;
    // LFO
    float lfoRate = 0.45f, lfoInitial = 0; bool lfoSaw = false, lfoTri = true, lfoSquare = false;
    // WHEEL-MOD: miscela LFO/rumore e destinazioni
    float wmMix = 0; bool wmFreqA = true, wmFreqB = true, wmPwA = false, wmPwB = false, wmFilter = false;
    // VCO A
    float freqA = 0; bool sawA = true, pulseA = false; float pwA = 0.5f; bool sync = false;
    // VCO B
    float freqB = 0, fineB = 0; bool sawB = false, triB = false, pulseB = false; float pwB = 0.5f; bool lowFreqB = false, kbdB = true;
    // MIXER
    float mixA = 0.8f, mixB = 0, mixNoise = 0;
    // FILTRO
    float cutoff = 0.7f, res = 0, envAmt = 0; int kbd = 0; int filterType = 1;   // kbd: 0 spento, 1 meta', 2 intero; tipo 0 = A, 1 = B
    // INVILUPPI
    float fA = 0, fD = 0.4f, fS = 0.6f, fR = 0.3f;
    float aA = 0, aD = 0.4f, aS = 1, aR = 0.3f;
    // generali
    float glide = 0; bool unison = false, release = true; int voices = 5;
    float tolerance = 0.35f;     // componenti imprecisi: sync, forme d'onda, inseguimento, perdite tra oscillatori
    float vintage = 0.3f, velFilter = 0, velAmp = 0, bendRange = 2, tune = 0, volume = 0.8f, spread = 0;
};

class Synth
{
public:
    static constexpr int maxVoices = 10;
    void prepare (double sampleRate);
    void setParams (const Params& p) { prm = p; }
    void noteOn (int note, int velocity);
    void noteOff (int note);
    void sustain (bool down);
    void pitchBend (float v) { bend = v; }
    void modWheel (float v) { wheel = v; }
    void panic();
    void render (float* left, float* right, int n);
    int activeVoices() const;
    std::array<bool, maxVoices> voiceOn() const;
    float lfoValue() const { return lfoOut; }

private:
    struct Env
    {
        float value = 0; int stage = 0;                   // 0 fermo, 1 attacco, 2 decadimento/sostegno, 3 rilascio
        float tick (float a, float d, float s, float r, double sr);
    };
    struct Voice
    {
        int note = -1; bool gate = false; float vel = 1; uint32_t age = 0;
        float pitch = 60, target = 60;                    // in semitoni, per il glide
        double phA = 0, phB = 0;
        float outB = 0, prevA = 0, pwSmA = .5f, pwSmB = .5f;
        bool pulseHighA = true;
        Env fenv, aenv;
        std::array<float, 4> s {};
        // carattere vintage: ogni voce un po' diversa
        float detuneA = 0, detuneB = 0, cutOffset = 0, envScale = 1, drift = 0, driftTarget = 0;
        float pan = 0;
        // tolleranze dei componenti, fisse per ogni voce
        float sawCurveA = 0, sawCurveB = 0, pwOffA = 0, pwOffB = 0, syncReset = 0, trackA = 0, trackB = 0;
    };
    Voice* pickVoice (int note);
    void startVoice (Voice&, int note, int vel, bool legato);
    void releaseNote (int note);
    float renderVoice (Voice&, float lfoMod, float noise, float wheelAmt, float noiseMod);

    Params prm;
    double sr = 48000;
    std::array<Voice, maxVoices> v;
    uint32_t counter = 0;
    float bend = 0, wheel = 0;
    bool sustainDown = false;
    std::vector<int> held, sustained;
    double lfoPhase = 0; float lfoOut = 0, noiseLp = 0;
    std::minstd_rand rng { 5 };
    std::uniform_real_distribution<float> uni { -1.f, 1.f };
};
}
