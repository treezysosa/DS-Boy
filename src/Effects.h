struct Effects {
    double sr = 44100;
    AudioBuffer<float> echo;
    int cursor = 0, counter = 0, validFrames = 0;
    float held[2]{}, lo[2]{}, band[2]{};
    uint32_t seed = 123;
    void prepare(double rate) {
        sr = rate;
        echo.setSize(2, int(sr * 9) + 2);
        echo.clear();
        silence();
    }
    void silence() {
        // Invalidate previous taps in constant time, without clearing seconds of audio on the callback.
        validFrames = cursor = counter = 0;
        for (int c = 0; c < 2; c++)
            held[c] = lo[c] = band[c] = 0;
    }
    void process(float *x, const Values &p, double beat, double phase, int fx) {
        float dt = p[23] > .01f ? float(beat * p[23] * (p[36] > .5 ? 2. / 3 : 1)) : p[19];
        int delay = jlimit(1, echo.getNumSamples() - 1, int(dt * sr));
        int back = (cursor + echo.getNumSamples() - delay) % echo.getNumSamples();
        float delayed[2]{};
        if (validFrames >= delay)
            for (int c = 0; c < 2; c++)
                delayed[c] = echo.getSample(c, back);
        validFrames = jmin(validFrames + 1, echo.getNumSamples());
        float motion = float(.5 + .5 * sin(phase * MathConstants<double>::twoPi));
        float cutoff = (fx & 2048) ? 200 + motion * 7000 : p[10] * (1 - p[12] * motion * .95f);
        float g = float(tan(MathConstants<double>::pi * jmin(sr * .45, double(cutoff)) / sr)),
              r = 1 / p[11];
        for (int c = 0; c < 2; c++) {
            float a = x[c];
            seed = 1664525u * seed + 1013904223u;
            float colour = tanhf(a * p[1] + p[2] * .3f) - tanhf(p[2] * .3f);
            a += p[4] * ((colour - a) * p[0] + p[3] * (float(seed) / 2147483648.f - 1));
            float hp = (a - (r + g) * band[c] - lo[c]) / (1 + g * (g + r));
            float bp = band[c] + g * hp, lp = lo[c] + g * bp;
            band[c] = bp + g * hp;
            lo[c] = lp + g * bp;
            float filtered = p[13] < .5 ? lp : p[13] < 1.5 ? hp : bp;
            a += ((fx & 2048) ? 1.f : p[14]) * (filtered - a);
            float levels = exp2f(p[15] - 1);
            if (counter == 0)
                held[c] = a + p[17] * (roundf(a * levels) / levels - a);
            a += p[18] * (held[c] - a);
            float d = delayed[c] + p[22] * (delayed[1 - c] - delayed[c]);
            echo.setSample(c, cursor, jlimit(-4.f, 4.f, ((fx & 4096) ? 1.f : p[21]) * a + p[20] * d));
            x[c] = (a + d) * p[28] * p[31] * Decibels::decibelsToGain(p[29]) *
                   jmin(1.f, 1 + (c ? 1 : -1) * p[30]);
            if (!std::isfinite(x[c]))
                x[c] = lo[c] = band[c] = 0;
        }
        if (++counter >= int(p[16]))
            counter = 0;
        cursor = (cursor + 1) % echo.getNumSamples();
    }
};
