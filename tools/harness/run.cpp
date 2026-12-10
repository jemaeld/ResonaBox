// Offline test harness for a Resona DSP core (dsp.cpp): no SDK needed.
//   ./run synth out.wav          -> renders a synthetic plucked-guitar phrase through the module
//   ./run in.wav out.wav         -> processes a 48 kHz mono 16-bit WAV (e.g. your DI guitar)
// Also checks: finite output, random block sizes 1..256, reset determinism.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "dsp.h"
#include PROBE

static std::vector<float> read_wav(const char *path) {
    std::vector<float> v; FILE *f = fopen(path, "rb"); if (!f) { perror(path); exit(1); }
    char id[4]; uint32_t sz; fseek(f, 12, SEEK_SET);
    uint16_t ch = 1, bits = 16; uint32_t rate = 48000;
    while (fread(id, 1, 4, f) == 4 && fread(&sz, 4, 1, f) == 1) {
        if (!memcmp(id, "fmt ", 4)) { uint16_t fmt; fread(&fmt, 2, 1, f); fread(&ch, 2, 1, f); fread(&rate, 4, 1, f);
            fseek(f, 6, SEEK_CUR); fread(&bits, 2, 1, f); fseek(f, sz - 16, SEEK_CUR); }
        else if (!memcmp(id, "data", 4)) { std::vector<int16_t> s(sz / 2); fread(s.data(), 2, s.size(), f);
            for (size_t i = 0; i < s.size(); i += ch) v.push_back(s[i] / 32768.0f); break; }
        else fseek(f, sz, SEEK_CUR);
    }
    fclose(f);
    if (rate != 48000 || bits != 16) fprintf(stderr, "warning: expected 48 kHz 16-bit (got %u Hz, %u bit)\n", rate, bits);
    return v;
}
static void write_wav(const char *path, const std::vector<float> &v) {
    FILE *f = fopen(path, "wb"); uint32_t n = v.size() * 2, rate = 48000, br = 96000, s32 = 16, total = 36 + n;
    uint16_t pcm = 1, ch = 1, ba = 2, bits = 16;
    fwrite("RIFF", 1, 4, f); fwrite(&total, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&s32, 4, 1, f);
    fwrite(&pcm, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&rate, 4, 1, f); fwrite(&br, 4, 1, f);
    fwrite(&ba, 2, 1, f); fwrite(&bits, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&n, 4, 1, f);
    for (float x : v) { int s = (int)lrintf(fmaxf(-1.f, fminf(1.f, x)) * 32767.f); int16_t t = s; fwrite(&t, 2, 1, f); }
    fclose(f);
}
// Karplus-Strong pluck, roughly a DI guitar level.
static void pluck(std::vector<float> &buf, double t0, double dur, double hz, unsigned &seed) {
    size_t start = t0 * 48000, n = dur * 48000; int N = (int)(48000 / hz);
    std::vector<float> line(N); for (auto &x : line) { seed = seed * 1664525u + 1013904223u; x = ((seed >> 8) / 8388608.0f - 1.0f) * 0.5f; }
    int idx = 0; float prev = 0;
    for (size_t i = 0; i < n && start + i < buf.size(); ++i) {
        float y = line[idx]; float nx = 0.4985f * (y + line[(idx + 1) % N]);
        line[idx] = nx; idx = (idx + 1) % N; prev = y;
        float fade = i > n - 480 ? (n - i) / 480.0f : 1.0f;   // mute at the end
        buf[start + i] = buf[start + i] * (i < 48 ? 1 - i / 48.0f : 0) + prev * fade;
    }
}
static double midi(int m) { return 440.0 * pow(2.0, (m - 69) / 12.0); }

static std::vector<float> run(const std::vector<float> &in, bool random_blocks, Dsp &d) {
    std::vector<float> out(in.size()); size_t i = 0; unsigned s = 12345;
    while (i < in.size()) { s = s * 1103515245u + 12345u; uint32_t n = random_blocks ? 1 + (s >> 16) % 256 : 64;
        if (i + n > in.size()) n = in.size() - i; dsp_process(d, &in[i], &out[i], n); i += n; }
    return out;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s (synth|in.wav) out.wav [param=value ...]\n", argv[0]); return 1; }
    std::vector<float> in;
    if (!strcmp(argv[1], "synth")) {
        // An original test phrase in A minor (MIDI notes), with rests and some low notes.
        const int notes[][2] = {{57,2},{60,2},{64,2},{62,2},{60,2},{59,2},{57,4},{0,2},
                                {69,2},{67,2},{64,4},{0,2},{45,4},{52,4},{40,4},{0,4}};
        const double eighth = 0.23;   // 130 bpm eighth notes
        in.assign(48000 * 9, 0.0f); double t = 0.3; unsigned seed = 1;
        for (auto &nt : notes) { double dur = nt[1] * eighth; if (nt[0]) pluck(in, t, dur * 0.97, midi(nt[0]), seed); t += dur; }
    } else in = read_wav(argv[1]);

    static Dsp d; dsp_init(d);
    for (int a = 3; a < argc; ++a) { unsigned idx; float v; if (sscanf(argv[a], "%u=%f", &idx, &v) == 2) dsp_param(d, idx, v); }

    // Pitch log: what the tracker hears, every 50 ms.
    std::vector<float> out(in.size());
    for (size_t i = 0; i < in.size(); i += 64) {
        uint32_t n = in.size() - i < 64 ? in.size() - i : 64;
        dsp_process(d, &in[i], &out[i], n);
        if ((i / 64) % 37 == 0) {
            float hz = d.last_period_16k > 0 ? 16000.f / d.last_period_16k : 0;
            float synth = synth_hz(d);
            if (hz > 0 || synth_amp(d) > 0.01f) {
                int m = hz > 0 ? (int)lrintf(69 + 12 * log2f(hz / 440)) : 0;
                static const char *nm[] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
                printf("t=%5.2fs  guitar %7.1f Hz %-3s%d  synth %7.1f Hz  amp %.2f\n", i / 48000.0, hz,
                       m ? nm[m % 12] : "-", m ? m / 12 - 1 : 0, synth, synth_amp(d));
            }
        }
    }
    float peak = 0; bool finite = true; for (float x : out) { finite &= std::isfinite(x); peak = fmaxf(peak, fabsf(x)); }
    write_wav(argv[2], out);

    // Checks: random block sizes and reset determinism.
    dsp_reset(d); auto a = run(in, true, d); dsp_reset(d); auto b = run(in, true, d);
    bool same = a == b; for (float x : a) finite &= std::isfinite(x);
    // Stress: loud noise and DC must stay finite and bounded.
    std::vector<float> noise(48000 * 2); unsigned s = 7; for (auto &x : noise) { s = s * 1664525u + 1013904223u; x = ((s >> 8) / 8388608.0f - 1.0f) * 8.0f; }
    dsp_reset(d); auto c = run(noise, true, d); float cpk = 0; for (float x : c) { finite &= std::isfinite(x); cpk = fmaxf(cpk, fabsf(x)); }
    printf("\npeak %.3f | finite %s | reset deterministic %s | noise-stress peak %.2f | state %zu bytes\n",
           peak, finite ? "yes" : "NO", same ? "yes" : "NO", cpk, sizeof(Dsp));
    return finite && same ? 0 : 2;
}
