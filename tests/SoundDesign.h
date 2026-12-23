int checkSoundDesign() {
    Values defaults{};
    for (int i = 0; i < N; ++i)
        defaults[i] = controls[i].init;
    VERIFY(checkedValue(11, std::numeric_limits<float>::quiet_NaN()) == defaults[11]);
    VERIFY(checkedValue(20, 5.f) == controls[20].high);

    // Exercise every dial in a patch where dependent stages are audible.
    Project song;
    song.sample = std::make_shared<Sample>();
    song.sample->rate = 48000;
    song.sample->data.setSize(2, 16000);
    song.cuts = {0, 16000};
    for (int i = 0; i < 16000; ++i)
        for (int c = 0; c < 2; ++c)
            song.sample->data.setSample(c, i, float(.3 * sin(i * (.15 + .02 * c)) + .12 * cos(.92 * i)));
    Values patch = defaults;
    patch[0] = .6f;
    patch[10] = 2500;
    patch[15] = 5;
    patch[17] = patch[18] = .8f;
    patch[19] = .02f;
    patch[21] = .5f;
    patch[25] = .04f;
    patch[26] = .65f;
    patch[39] = 1;
    Engine e;
    e.prepare(48000, patch);
    auto render = [&](Values v) {
        e.event(song, {-1, 0});
        e.p = v;
        e.event(song, {60, 1});
        std::vector<float> audio(24000);
        for (int i = 0; i < 12000; ++i) {
            if (i == 6000)
                e.event(song, {60, 0});
            e.frame(song, v, 120, audio.data() + 2 * i);
        }
        return audio;
    };
    auto reference = render(patch);
    for (int dial = 0; dial < 34; ++dial) {
        int i = dial == 33 ? delayMix : dial;
        Values changed = patch;
        changed[i] = patch[i] == controls[i].high ? controls[i].low : controls[i].high;
        auto result = render(changed);
        double diff = 0;
        for (size_t n = 0; n < result.size(); ++n)
            diff += std::abs(result[n] - reference[n]);
        if (!(diff > .01 && std::isfinite(diff))) {
            std::cerr << "No valid audio difference for " << controls[i].id << std::endl;
            return 1;
        }
    }
    auto energy = [&](int type, double hz) {
        auto v = defaults;
        v[10] = 1000;
        v[13] = float(type);
        e.bus.silence();
        double power = 0;
        for (int i = 0; i < 4800; ++i) {
            float y[2]{float(sin(MathConstants<double>::twoPi * hz * i / 48000)), 0};
            e.bus.process(y, v, .5, 0, 0);
            if (i >= 2400)
                power += y[0] * y[0];
        }
        return power;
    };
    VERIFY(energy(0, 100) > 100 * energy(0, 8000));
    VERIFY(energy(1, 8000) > 100 * energy(1, 100));
    VERIFY(energy(2, 1000) > 10 * energy(2, 100));
    VERIFY(energy(2, 1000) > 10 * energy(2, 8000));
    auto crusher = defaults;
    crusher[14] = 0;
    crusher[15] = 3;
    crusher[16] = 4;
    crusher[17] = crusher[18] = crusher[28] = 1;
    e.bus.silence();
    for (int i = 0; i < 8; ++i) {
        float y[2]{i == 0 ? .32f : .69f, 0};
        e.bus.process(y, crusher, .5, 0, 0);
        VERIFY(y[0] == (i < 4 ? .25f : .75f));
    }
    for (int rate : {44100, 48000, 96000}) {
        auto v = defaults;
        v[14] = 0;
        v[28] = 1;
        v[21] = 1;
        v[22] = 1;
        v[23] = .5f;
        v[20] = .5f;
        v[delayMix] = 1;
        e.prepare(rate, v);
        for (int i = 0; i <= rate / 2; ++i) {
            float x[2]{i == 0 ? 1.f : 0.f, 0};
            e.bus.process(x, v, .5, 0, 0);
            VERIFY(x[1] == (i == rate / 4 ? 1.f : 0.f));
            VERIFY(x[0] == (i == rate / 2 ? .5f : 0.f));
        }
        v[23] = 1;
        float x[2]{};
        e.bus.process(x, v, .5, 0, 0);
        VERIFY(e.bus.remaining > 0 && e.bus.tap == rate / 4);
        for (int i = 0; i < rate / 50; ++i) {
            float y[2]{};
            e.bus.process(y, v, .5, 0, 0);
        }
        VERIFY(e.bus.remaining == 0 && e.bus.tap == rate / 2);
        v[28] = 0;
        for (int i = 0; i < rate / 100; ++i) {
            float y[2]{};
            e.frame(song, v, 120, y);
        }
        VERIFY(std::abs(e.p[28] - exp(-.01 / .007)) < .001);
        v = defaults;
        v[39] = 1;
        v[24] = .2f;
        e.prepare(rate, v);
        e.event(song, {60, 1});
        for (int i = 0; i < rate / 100; ++i) {
            float y[2]{};
            e.frame(song, v, 120, y);
        }
        double level = e.voices[0].envelope;
        VERIFY(level > .049 && level < .051);
        e.event(song, {60, 0});
        for (int i = 0; i < rate / 100; ++i) {
            float y[2]{};
            e.frame(song, v, 120, y);
        }
        VERIFY(e.voices[0].envelope == level && e.voices[0].release > .009);
        v[11] = 8;
        v[20] = .94f;
        v[21] = 1;
        v[19] = .01f;
        for (int i = 0; i < rate; ++i) {
            v[10] = i % 200 < 100 ? 30.f : 20000.f;
            v[13] = float((i / 257) % 3);
            float y[2]{i == 100 ? std::numeric_limits<float>::infinity() : .8f, -.6f};
            e.bus.process(y, v, .5, 0, 0);
            VERIFY(std::isfinite(y[0]) && std::isfinite(y[1]) && std::abs(y[0]) < 100);
        }
    }
    std::cout << "34 DSP dials, stereo taps, smoothing, early release and stability passed" << std::endl;
    return 0;
}

int checkMeters() {
    Processor p;
    p.model.sample = std::make_shared<Sample>();
    auto &s = *p.model.sample;
    s.rate = 48000;
    s.data.setSize(2, 512);
    s.data.clear();
    for (int i = 0; i < 512; ++i)
        s.data.setSample(0, i, .8f);
    p.model.cuts = {0, 512};
    p.publish();
    p.set(29, 12);
    p.prepareToPlay(48000, 512);
    MidiBuffer midi;
    midi.addEvent(MidiMessage::noteOn(1, 60, 1.f), 0);
    AudioBuffer<float> b(2, 512);
    p.processBlock(b, midi);
    VERIFY(p.clipped[0] && !p.clipped[1] && p.meter[0] > 1.f);
    for (int i = 0; i < 50; ++i)
        p.processBlock(b, midi);
    VERIFY(p.clipped[0] && p.meter[0] < 1.f);
    for (int i = 0; i < 50; ++i)
        p.processBlock(b, midi);
    VERIFY(!p.clipped[0]);
    return 0;
}
