struct Effects {
    double sr = 44100;
    AudioBuffer<float> echo;
    int cursor = 0, counter = 0, validFrames = 0;
    int tap = 0, nextTap = 0, remaining = 0, fadeFrames = 1;
    float held[2]{}, lo[2]{}, band[2]{};
    uint32_t seed = 123;
    void prepare(double rate) {
        sr = rate;
        fadeFrames = jmax(1, int(sr * .012));
        echo.setSize(2, int(sr * 16) + 2);
        echo.clear();
        silence();
    }
    void silence() {
        // Invalidate previous taps in constant time, without clearing seconds of audio on the callback.
        validFrames = cursor = counter = tap = nextTap = remaining = 0;
        for (int c = 0; c < 2; c++)
            held[c] = lo[c] = band[c] = 0;
    }
    void process(float *x, const Values &p, double beat, double phase, int fx) {
        float dt = p[23] > .01f ? float(beat * p[23] * (p[36] > .5 ? 2. / 3 : 1)) : p[19];
        const int delay = jlimit(1, echo.getNumSamples() - 1, int(dt * sr + .5));
        if (!tap)
            tap = delay;
        // Finish the current blend before accepting another automated target.
        if (!remaining && tap != delay) {
            nextTap = delay;
            remaining = fadeFrames;
        }
        auto read = [&](int c, int offset) {
            if (validFrames < offset)
                return 0.f;
            int back = cursor - offset;
            return echo.getSample(c, back < 0 ? back + echo.getNumSamples() : back);
        };
        float delayed[2]{};
        for (int c = 0; c < 2; ++c) {
            delayed[c] = read(c, tap);
            if (remaining)
                delayed[c] += (read(c, nextTap) - delayed[c]) * (1.f - float(remaining) / fadeFrames);
        }
        if (remaining && --remaining == 0)
            tap = nextTap;
        validFrames = jmin(validFrames + 1, echo.getNumSamples());
        float motion = (p[12] != 0 || (fx & 2048))
                           ? float(.5 + .5 * sin(phase * MathConstants<double>::twoPi))
                           : 0.f;
        float cutoff = (fx & 2048) ? 200 + motion * 7000 : p[10] * (1 - p[12] * motion * .95f);
        float g = float(tan(MathConstants<double>::pi * jmin(sr * .45, double(cutoff)) / sr)),
              r = 1 / p[11];
        const float levels = exp2f(p[15] - 1);
        const float gain = p[28] * p[31] * Decibels::decibelsToGain(p[29]);
        const float wet = jmin(1.f, 2 * p[delayMix]), dry = jmin(1.f, 2 * (1 - p[delayMix]));
        const float bias = p[2] * .3f;
        const float dc = p[0] > 0 ? tanhf(bias) : 0.f;
        for (int c = 0; c < 2; c++) {
            float a = std::isfinite(x[c]) ? x[c] : 0.f;
            seed = 1664525u * seed + 1013904223u;
            float colour = p[0] > 0 ? tanhf(a * p[1] + bias) - dc : a;
            a += p[4] * ((colour - a) * p[0] + p[3] * (float(seed) / 2147483648.f - 1));
            float hp = (a - (r + g) * band[c] - lo[c]) / (1 + g * (g + r));
            float bp = band[c] + g * hp, lp = lo[c] + g * bp;
            band[c] = bp + g * hp;
            lo[c] = lp + g * bp;
            // Interpolate adjacent filter outputs during type automation.
            float filtered = p[13] <= 1 ? lp + p[13] * (hp - lp) : hp + (p[13] - 1) * (bp - hp);
            a += ((fx & 2048) ? 1.f : p[14]) * (filtered - a);
            if (!std::isfinite(a))
                a = lo[c] = band[c] = 0;
            if (counter == 0)
                held[c] = a + p[17] * (roundf(a * levels) / levels - a);
            a += p[18] * (held[c] - a);
            float d = delayed[c] + p[22] * (delayed[1 - c] - delayed[c]);
            echo.setSample(c, cursor, jlimit(-4.f, 4.f, ((fx & 4096) ? 1.f : p[21]) * a + p[20] * d));
            x[c] = (dry * a + wet * d) * gain * jmin(1.f, 1 + (c ? 1 : -1) * p[30]);
            if (!std::isfinite(x[c]))
                x[c] = lo[c] = band[c] = 0;
        }
        if (++counter >= int(p[16] + .5f))
            counter = 0;
        cursor = (cursor + 1) % echo.getNumSamples();
    }
};
