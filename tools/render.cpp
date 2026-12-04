// IlProfeta - prova del motore senza JUCE: scrive WAV e controlla livelli e valori non validi.
#include "Synth.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
using namespace ilprofeta;
static const int SR = 48000;

static void writeWav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R)
{
    FILE* f = std::fopen (path.c_str(), "wb"); if (! f) return;
    auto u32 = [&] (uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto u16 = [&] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    const uint32_t n = (uint32_t) L.size();
    std::fwrite ("RIFF", 1, 4, f); u32 (36 + n * 4); std::fwrite ("WAVEfmt ", 1, 8, f);
    u32 (16); u16 (1); u16 (2); u32 (SR); u32 (SR * 4); u16 (4); u16 (16);
    std::fwrite ("data", 1, 4, f); u32 (n * 4);
    for (uint32_t i = 0; i < n; ++i) for (float x : { L[i], R[i] }) u16 ((uint16_t) (int16_t) std::lround (std::fmax (-1.f, std::fmin (1.f, x)) * 32767.f));
    std::fclose (f);
}

struct Ev { double t; int note; bool on; };
static void play (const char* name, Params p, std::vector<Ev> ev, double len, const std::string& dir)
{
    Synth s; s.prepare (SR); s.setParams (p);
    std::vector<float> L ((size_t) (len * SR)), R (L.size());
    size_t e = 0; float pk = 0; bool bad = false;
    std::sort (ev.begin(), ev.end(), [] (const Ev& a, const Ev& b) { return a.t < b.t; });
    for (size_t i = 0; i < L.size(); i += 64)
    {
        const double t = (double) i / SR;
        while (e < ev.size() && ev[e].t <= t) { if (ev[e].on) s.noteOn (ev[e].note, 100); else s.noteOff (ev[e].note); ++e; }
        s.render (&L[i], &R[i], (int) std::min<size_t> (64, L.size() - i));
    }
    double rms = 0;
    for (size_t i = 0; i < L.size(); ++i) { if (! std::isfinite (L[i]) || ! std::isfinite (R[i])) bad = true; pk = std::fmax (pk, std::fmax (std::fabs (L[i]), std::fabs (R[i]))); rms += L[i] * L[i]; }
    std::printf ("%-16s picco %.2f  rms %5.1f dB %s\n", name, pk, 10 * std::log10 (rms / L.size() + 1e-12), bad ? "NAN!" : "");
    writeWav (dir + "/" + name + ".wav", L, R);
}

int main (int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : ".";
    std::vector<Ev> chords;
    const int prog[4][4] = { { 57, 60, 64, 69 }, { 53, 57, 60, 65 }, { 55, 59, 62, 67 }, { 52, 55, 59, 64 } };
    for (int c = 0; c < 4; ++c) for (int k = 0; k < 4; ++k) { chords.push_back ({ c * 1.0, prog[c][k], true }); chords.push_back ({ c * 1.0 + .9, prog[c][k], false }); }
    std::vector<Ev> lead;
    const int mel[8] = { 69, 72, 76, 74, 72, 69, 67, 69 };
    for (int i = 0; i < 8; ++i) { lead.push_back ({ i * .4, mel[i], true }); lead.push_back ({ i * .4 + .35, mel[i], false }); }

    Params brass; brass.sawA = true; brass.sawB = true; brass.mixB = .8f; brass.fineB = .08f; brass.cutoff = .4f; brass.res = .15f; brass.envAmt = .55f;
    brass.fA = .3f; brass.fD = .5f; brass.fS = .5f; brass.aA = .2f; brass.aR = .35f; brass.kbd = 1;
    play ("ottoni", brass, chords, 5, dir);

    Params sync; sync.sync = true; sync.sawA = true; sync.freqA = 7; sync.pmEnv = .7f; sync.pmFreqA = true; sync.cutoff = .65f; sync.envAmt = .2f;
    sync.fD = .45f; sync.fS = .2f; sync.glide = .3f; sync.sawB = false; sync.mixB = 0;
    play ("sync_solista", sync, lead, 3.5, dir);

    Params bell; bell.pulseA = true; bell.sawA = false; bell.triB = true; bell.freqB = 19; bell.pmOscB = .55f; bell.pmFreqA = true; bell.cutoff = .75f;
    bell.aD = .6f; bell.aS = 0; bell.aR = .6f;
    play ("campana_polymod", bell, chords, 5, dir);

    Params strings; strings.sawA = true; strings.pulseB = true; strings.mixB = .7f; strings.pwB = .3f; strings.fineB = .1f; strings.cutoff = .6f;
    strings.aA = .5f; strings.aR = .55f; strings.lfoInitial = .25f; strings.wmPwB = true; strings.wmFreqA = false; strings.wmFreqB = false; strings.spread = .6f;
    play ("archi", strings, chords, 5, dir);

    std::vector<Ev> bass; const int bl[8] = { 33, 33, 45, 33, 36, 36, 38, 40 };
    for (int i = 0; i < 16; ++i) { bass.push_back ({ i * .25, bl[i % 8], true }); bass.push_back ({ i * .25 + .18, bl[i % 8], false }); }
    Params b; b.sawA = true; b.pulseB = true; b.freqB = -12; b.mixB = .7f; b.cutoff = .28f; b.res = .5f; b.envAmt = .5f; b.fD = .3f; b.fS = 0; b.filterType = 0;
    play ("basso", b, bass, 4.5, dir);

    Params uni = brass; uni.unison = true; uni.vintage = .8f; uni.glide = .25f;
    play ("unison", uni, lead, 3.5, dir);

    Params res; res.sawA = true; res.cutoff = .4f; res.res = 1.f; res.envAmt = .4f; res.kbd = 2;
    play ("risonanza_max", res, chords, 5, dir);
    res.filterType = 0;
    play ("risonanza_max_A", res, chords, 5, dir);

    std::vector<Ev> big; for (int k = 0; k < 10; ++k) big.push_back ({ 0.0, 36 + k * 4, true });
    Params full = brass; full.voices = 10; full.cutoff = 1.f; full.mixNoise = .5f; full.fA = 0; full.aA = 0;
    play ("dieci_voci", full, big, 2, dir);
    return 0;
}
