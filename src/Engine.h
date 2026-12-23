#include "Stretch.h"
struct Voice {
    Stretch stretch;
    int key = -1, begin = 0, end = 0;
    int source = 0;
    int grain = -1;
    double envelope = 0, gate = 1, anchor = 0, releaseTime = 0;
    float last[2]{};
    double pos = 0, age = 0, release = -1, ratio = 1;
    float velocity = 0;
};
struct Engine {
    Effects bus;
    Values p{};
    Voice voices[32];
    int fx = 0;
    PerformanceKeys keys;
    float tail[2]{};
    double decay = 0;
    float smooth = 0;
    void retire(Voice &v) {
        if (v.key >= 0)
            for (int c = 0; c < 2; ++c)
                tail[c] += v.last[c];
        v = {};
    }
    void configure(const Values &settings) {
        if ((settings[33] > .5) != (p[33] > .5))
            for (auto &v : voices)
                retire(v);
        keys.configure(settings[33] > .5, settings[40] > .5, fx);
        p[8] = settings[8];
        p[9] = settings[9];
        for (int i = 33; i < delayMix; ++i)
            p[i] = settings[i];
        for (int i = int(p[41]); i < 32; ++i)
            if (voices[i].key >= 0)
                retire(voices[i]);
    }
    double sr = 44100, clock = 0, stop = 0, head = 0;
    void prepare(double rate, Values settings) {
        sr = rate;
        decay = exp(-1 / (.0006 * sr));
        smooth = float(-std::expm1(-1 / (.007 * rate)));
        bus.prepare(rate);
        p = settings;
        reset();
    }
    void reset() {
        for (auto &v : voices)
            v = {};
        fx = 0;
        keys = {};
        keys.latch = p[40] > .5;
        tail[0] = tail[1] = 0;
        clock = head = stop = 0;
    }
    void event(const Project &s, Event e) {
        if (e.key == -1) {
            bus.silence();
            reset();
            return;
        }
        if (e.source == variationSource) {
            for (auto &voice : voices)
                if (voice.source == variationSource)
                    retire(voice);
            if (e.velocity <= 0)
                return;
        }
        int m = mapping(e.key);
        if (m < 0 && p[33] < .5 && e.slice < 0) {
            keys.press(-m - 1, e.source, e.velocity > 0, fx);
            return;
        }
        if (e.velocity <= 0) {
            for (auto &v : voices)
                if (v.key == e.key && v.source == e.source && (p[39] > .5 || p[35] > .5 || (fx & 16384)) &&
                    v.release < 0) {
                    v.release = 0;
                    v.releaseTime = (fx & 16384) ? 1.5 : p[27];
                    break;
                }
            return;
        }
        if (!s.sample)
            return;
        bool full = e.slice == -2 || (e.slice < 0 && p[33] > .5);
        int i = e.slice >= 0 ? e.slice : s.bank * 21 + m - 1;
        if (!full && ((m <= 0 && e.slice < 0) || i < 0 || i + 1 >= int(s.cuts.size())))
            return;
        int a = full ? 0 : s.cuts[i], b = full ? s.sample->size() : s.cuts[i + 1];
        auto *v = voices;
        for (int k = 0; k < int(p[41]); k++) {
            if (voices[k].key < 0) {
                v = &voices[k];
                break;
            }
            // Prefer a fading voice, then the oldest note.
            if (voices[k].release > v->release ||
                (voices[k].release == v->release && voices[k].age > v->age))
                v = &voices[k];
        }
        retire(*v);
        v->source = e.source;
        v->key = e.key;
        v->velocity = e.velocity;
        v->begin = a + int(double(b - a) * p[8]);
        v->end = jlimit(v->begin + 1, b, a + int(double(b - a) * p[9]));
        v->ratio = full ? exp2((e.key - 60) / 12.) : 1;
        v->pos = ((p[38] > .5) != bool(fx & 1)) ? v->end - v->begin - 1 : 0;
    }
    void frame(const Project &s, const Values &target, double bpm, float *out) {
        // Timing changes use the bus crossfade. Trim values apply to the next trigger.
        for (int i = 0; i < 33; ++i)
            p[i] += (target[i] - p[i]) * smooth;
        p[delayMix] += (target[delayMix] - p[delayMix]) * smooth;
        p[19] = target[19];
        p[23] = target[23];
        double beat = 60 / (p[34] > .5 ? bpm : s.tempo), phase = clock / beat;
        if (fx & 512)
            stop = jmin(1., stop + 1 / (sr * beat));
        else
            stop = 0;
        // Trigger allocation and configure both respect the current voice limit.
        double transpose = 0;
        const int limit = int(p[41]);
        for (int index = 0; index < limit; ++index) {
            auto &v = voices[index];
            if (v.key < 0 || !s.sample)
                continue;
            auto &sample = *s.sample;
            double len = v.end - v.begin;
            const double before = v.pos;
            if (transpose == 0)
                transpose = exp2((p[5] + p[6] / 100) / 12.);
            double pitch = v.ratio * transpose;
            double speed = p[7] * (p[34] > .5 ? bpm / s.tempo : 1);
            double dir = ((p[38] > .5) != bool(fx & 1)) ? -1 : 1;
            double base =
                dir * sample.rate / sr * ((fx & 128) ? .5 : 1) * ((fx & 256) ? 2 : 1) * (1 - stop);
            double delta = base * pitch * speed;
            double period = beat * (p[36] > .5 ? 2. / 3 : 1);
            if ((fx & 112) && v.source != variationSource) {
                double repeat = period / ((fx & 64) ? 4 : (fx & 32) ? 2 : 1);
                if (fmod(v.age + .5 / sr, repeat) < 1 / sr)
                    v.pos = dir > 0 ? 0 : len - 1;
            }
            if (v.pos >= len || v.pos < 0) {
                if (v.source != variationSource && (p[35] > .5 || fx & 1136))
                    v.pos -= len * floor(v.pos / len);
                else {
                    retire(v);
                    continue;
                }
            }
            // Freeze a local 45 ms grain, with a 3 ms fade at either edge.
            double window = 1;
            if ((fx & 1024) && v.source != variationSource) {
                if (v.grain < 0) {
                    v.anchor = v.pos;
                    v.grain = 0;
                }
                const int frames = int(sr * .045 + .5);
                if (v.grain >= frames) {
                    v.grain = 0;
                    v.pos = v.anchor;
                }
                window = jmin(1., jmin(v.grain, frames - v.grain) / (.003 * sr));
                ++v.grain;
            } else
                v.grain = -1;
            double attack = (fx & 8192) ? .15 : p[24];
            if (v.release < 0)
                v.envelope =
                    v.age < attack ? v.age / attack : 1 - (1 - p[26]) * jmin(1., (v.age - attack) / p[25]);
            double amp = v.envelope;
            if (v.release >= 0) {
                amp *= jmax(0., 1 - v.release / v.releaseTime);
                v.release += 1 / sr;
                if (amp <= 0) {
                    retire(v);
                    continue;
                }
            }
            double gateLength = period / ((fx & 8) ? 4 : (fx & 4) ? 2 : 1);
            double gateTarget =
                (fx & 14) && (clock - floor(clock / gateLength) * gateLength) > gateLength * .5 ? 0 : 1;
            v.gate += jlimit(-500 / sr, 500 / sr, gateTarget - v.gate);
            amp *= v.gate * window * jmin(1., (1 - stop) * 10);
            amp *= v.velocity * jmin(1., jmin(v.pos + 1, len - v.pos) / (sample.rate * p[32]));
            auto &stretch = v.stretch;
            const bool clean = p[37] > .5 && std::abs(pitch - speed) > 1.e-6;
            if (!clean || before != v.pos)
                stretch.hop = 0;
            if (clean)
                stretch.advance(sample, v.begin, v.end - v.begin, v.pos, base * pitch, sr);
            for (int c = 0; c < 2; c++) {
                auto read = [&](double pos) {
                    pos -= len * floor(pos / len);
                    int i = v.begin + int(pos);
                    float x = sample.at(c, i);
                    return x + float(pos - floor(pos)) * (sample.at(c, jmin(i + 1, v.end - 1)) - x);
                };
                const float x =
                    clean ? float((1 - stretch.mix) * read(Stretch::inside(stretch.previous, len)) +
                                  stretch.mix * read(Stretch::inside(stretch.current, len)))
                          : read(v.pos);
                v.last[c] = float(amp * x);
                out[c] += v.last[c];
            }
            if (clean) {
                stretch.previous += base * pitch;
                stretch.current += base * pitch;
            }
            head = (v.begin + v.pos) / sample.size();
            v.pos += p[37] > .5 ? base * speed : delta;
            v.age += 1 / sr;
        }
        for (int c = 0; c < 2; ++c) {
            out[c] += tail[c];
            tail[c] = std::abs(tail[c]) < 1.e-8f ? 0.f : float(tail[c] * decay);
        }
        bus.process(out, p, beat, phase, fx);
        clock += 1 / sr;
    }
};
