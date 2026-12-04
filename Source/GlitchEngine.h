#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>

struct GlitchParams
{
    float chance = 0.35f;     // probability a glitch fires on each grid step
    int rateDiv = 16;         // grid: a glitch may start every 1/rateDiv note
    int sliceDiv = 32;        // length of the repeated slice: 1/sliceDiv note
    int repeats = 4;          // how many times the slice repeats
    float cutouts = 0.25f;    // probability an event is a drop-out instead of a stutter
    float reverse = 0.2f;     // probability a stutter plays backwards
    float variation = 0.3f;   // probability the slice is randomly halved or doubled
    float crush = 0.0f;       // bit / sample-rate reduction on glitched audio
    float mix = 1.0f;
};

// Records the incoming audio, and on random grid steps either loops the last
// slice of it (stutter, optionally reversed) or mutes it (cut-out).
class GlitchEngine
{
public:
    static constexpr int ringSize = 1 << 18;
    static constexpr int ringMask = ringSize - 1;
    static constexpr int xfade = 96;          // samples to fade in/out of an event
    static constexpr int seamFade = 24;       // samples to soften each loop seam

    void prepare(double sr)
    {
        sampleRate = sr;
        for (auto& r : ring) r.assign((size_t) ringSize, 0.0f);
        writeIdx = 0;
        running = false;
        blend = 0.0f;
        lastStep = -1;
        heldL = heldR = 0.0f;
        crushCounter = 0;
    }

    void process(float& l, float& r, long long stepIndex, double bpm, const GlitchParams& p)
    {
        const float liveL = l, liveR = r;

        writeIdx = (writeIdx + 1) & ringMask;
        ring[0][(size_t) writeIdx] = liveL;
        ring[1][(size_t) writeIdx] = liveR;

        if (stepIndex != lastStep)
        {
            lastStep = stepIndex;
            if (!running && blend <= 0.0f && rand01() < p.chance)
                startEvent(bpm, p);
        }

        float gL = liveL, gR = liveR;

        if (running || blend > 0.0f)
        {
            if (cut)
            {
                gL = gR = 0.0f;
            }
            else
            {
                const int idx = reversed ? (start + slice - 1 - pos) : (start + pos);
                float f = 1.0f;
                const int fade = std::min(seamFade, slice / 4);
                if (pos < fade) f = (float) pos / (float) fade;
                else if (pos >= slice - fade) f = (float) (slice - 1 - pos) / (float) fade;

                gL = ring[0][(size_t) (idx & ringMask)] * f;
                gR = ring[1][(size_t) (idx & ringMask)] * f;
                crushSample(gL, gR, p.crush);
            }

            if (++pos >= slice)
            {
                pos = 0;
                if (running && --repsLeft <= 0) running = false;
            }

            const float step = 1.0f / (float) xfade;
            blend = running ? std::min(1.0f, blend + step) : std::max(0.0f, blend - step);
        }

        const float outL = liveL * (1.0f - blend) + gL * blend;
        const float outR = liveR * (1.0f - blend) + gR * blend;
        l = liveL * (1.0f - p.mix) + outL * p.mix;
        r = liveR * (1.0f - p.mix) + outR * p.mix;
    }

    bool isGlitching() const { return running || blend > 0.0f; }

private:
    void startEvent(double bpm, const GlitchParams& p)
    {
        bpm = std::max(40.0, std::min(300.0, bpm));
        const double samplesPerBeat = sampleRate * 60.0 / bpm;

        int len = (int) (samplesPerBeat * 4.0 / (double) p.sliceDiv);
        if (rand01() < p.variation)
            len = rand01() < 0.5f ? len / 2 : len * 2;
        slice = std::max(64, std::min(ringSize / 16, len));

        cut = rand01() < p.cutouts;
        reversed = !cut && rand01() < p.reverse;
        repsLeft = cut ? std::max(1, p.repeats / 2) : std::max(1, p.repeats);
        start = (writeIdx - slice + 1) & ringMask;   // the slice that just played
        pos = 0;
        running = true;
    }

    void crushSample(float& l, float& r, float amount)
    {
        if (amount <= 0.001f) return;
        const int factor = 1 + (int) (amount * 15.0f);
        if (crushCounter == 0) { heldL = l; heldR = r; }
        crushCounter = (crushCounter + 1) % factor;

        const float levels = std::exp2(16.0f - amount * 11.0f) * 0.5f;
        l = std::round(heldL * levels) / levels;
        r = std::round(heldR * levels) / levels;
    }

    float rand01()
    {
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        return (float) (rng & 0xFFFFFF) / 16777216.0f;
    }

    double sampleRate = 44100.0;
    std::vector<float> ring[2];
    int writeIdx = 0;

    long long lastStep = -1;
    bool running = false, cut = false, reversed = false;
    int slice = 1024, pos = 0, repsLeft = 0, start = 0;
    float blend = 0.0f;

    float heldL = 0.0f, heldR = 0.0f;
    int crushCounter = 0;
    uint32_t rng = 2463534242u;
};
