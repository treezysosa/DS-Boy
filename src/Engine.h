struct Voice {
    int key = -1, begin = 0, end = 0;
    double pos = 0, age = 0, release = -1, ratio = 1;
    float velocity = 0;
};
struct Engine {
    Effects bus;
    Values p{};
    Voice voices[32];
    int fx = 0;
    double sr = 44100, clock = 0, stop = 0, head = 0;
    void prepare(double rate, Values settings) {
        sr = rate;
        bus.prepare(rate);
        p = settings;
        reset();
    }
    void reset() {
        for (auto &v : voices)
            v = {};
        fx = 0;
        clock = head = stop = 0;
    }
    void event(const Project &s, Event e) {
        if (e.key == -1) {
            reset();
            return;
        }
        int m = mapping(e.key);
        if (m < 0 && p[33] < .5 && e.slice < 0) {
            int bit = 1 << (-m - 1);
            if (p[40] > .5) {
                if (e.velocity > 0)
                    fx ^= bit;
            } else if (e.velocity > 0)
                fx |= bit;
            else
                fx &= ~bit;
            return;
        }
        if (e.velocity <= 0) {
            for (auto &v : voices)
                if (v.key == e.key && (p[39] > .5 || p[35] > .5) && v.release < 0)
                    v.release = 0;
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
            if (voices[k].age > v->age)
                v = &voices[k];
        }
        *v = {};
        v->key = e.key;
        v->velocity = e.velocity;
        v->begin = a + int((b - a) * p[8]);
        v->end = jlimit(v->begin + 1, b, a + int((b - a) * p[9]));
        v->ratio = full ? exp2((e.key - 60) / 12.) : 1;
        v->pos = ((p[38] > .5) != bool(fx & 1)) ? v->end - v->begin - 1 : 0;
    }
    void frame(const Project &s, const Values &target, double bpm, float *out) {
        for (int i = 0; i < N; i++)
            p[i] += i >= 33 ? target[i] - p[i] : (target[i] - p[i]) * .003f;
        double beat = 60 / bpm, phase = clock / beat;
        if (fx & 512)
            stop = jmin(1., stop + 1 / (sr * beat));
        else
            stop = 0;
        for (auto &v : voices) {
            if (v.key < 0 || !s.sample)
                continue;
            auto &sample = *s.sample;
            double len = v.end - v.begin;
            double pitch = v.ratio * exp2((p[5] + p[6] / 100) / 12.);
            double speed = p[7] * (p[34] > .5 ? bpm / s.tempo : 1);
            double dir = ((p[38] > .5) != bool(fx & 1)) ? -1 : 1;
            double base =
                dir * sample.rate / sr * ((fx & 128) ? .5 : 1) * ((fx & 256) ? 2 : 1) * (1 - stop);
            double delta = base * pitch * speed;
            double period = beat * (p[36] > .5 ? 2. / 3 : 1);
            if (fx & 1136) {
                double repeat = (fx & 1024) ? .045 : period / ((fx & 64) ? 4 : (fx & 32) ? 2 : 1);
                if (fmod(v.age, repeat) < 1 / sr)
                    v.pos = dir > 0 ? 0 : len - 1;
            }
            if (v.pos >= len || v.pos < 0) {
                if (p[35] > .5 || fx & 1136)
                    v.pos -= len * floor(v.pos / len);
                else {
                    v.key = -1;
                    continue;
                }
            }
            double attack = (fx & 8192) ? .15 : p[24];
            double amp =
                v.age < attack ? v.age / attack : 1 - (1 - p[26]) * jmin(1., (v.age - attack) / p[25]);
            if (v.release >= 0) {
                amp *= jmax(0., 1 - v.release / ((fx & 16384) ? 1.5 : p[27]));
                v.release += 1 / sr;
                if (amp <= 0) {
                    v.key = -1;
                    continue;
                }
            }
            if (fx & 14)
                if (fmod(clock, period / ((fx & 8)   ? 4
                                          : (fx & 4) ? 2
                                                     : 1)) > .5 * period /
                                                                 ((fx & 8)   ? 4
                                                                  : (fx & 4) ? 2
                                                                             : 1))
                    amp = 0;
            amp *= v.velocity * jmin(1., jmin(v.pos + 1, len - v.pos) / (sample.rate * p[32]));
            for (int c = 0; c < 2; c++) {
                auto read = [&](double pos) {
                    pos -= len * floor(pos / len);
                    int i = v.begin + int(pos);
                    float x = sample.at(c, i);
                    return x + float(pos - floor(pos)) * (sample.at(c, jmin(i + 1, v.end - 1)) - x);
                };
                float x = read(v.pos);
                if (p[37] > .5) {
                    double u = fmod(v.age, .08) / .08, w = .5 - .5 * cos(u * MathConstants<double>::twoPi);
                    double shift = base * (pitch - speed) * sr * .08;
                    x = float(w * read(v.pos + (u - .5) * shift) +
                              (1 - w) * read(v.pos + (u < .5 ? u : u - 1) * shift));
                }
                out[c] += float(amp * x);
            }
            head = (v.begin + v.pos) / sample.size();
            v.pos += p[37] > .5 ? base * speed : delta;
            v.age += 1 / sr;
        }
        bus.process(out, p, beat, phase, fx);
        clock += 1 / sr;
    }
};
