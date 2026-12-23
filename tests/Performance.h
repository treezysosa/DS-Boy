int checkPerformance() {
    Project song;
    song.sample = std::make_shared<Sample>();
    constexpr int rate = 48000;
    song.sample->rate = rate;
    song.sample->data.setSize(2, rate * 2);
    for (int i = 0; i < rate * 2; ++i)
        for (int c = 0; c < 2; ++c)
            song.sample->data.setSample(c, i, float(.25 + .15 * sin(i * .783) + i * .000001));
    song.cuts = {0, rate, rate * 2};
    Values settings{};
    for (int i = 0; i < N; ++i)
        settings[i] = controls[i].init;
    settings[14] = 0;
    settings[19] = .125f;
    settings[39] = 1;
    Engine e;
    e.prepare(rate, settings);
    auto tick = [&]() {
        float out[2]{};
        e.frame(song, settings, 120, out);
        return out[0];
    };
    auto render = [&](int key, float velocity) {
        e.event(song, {-1, 0});
        if (key)
            e.event(song, {key, 1});
        e.event(song, {60, velocity});
        std::vector<float> audio(36000);
        for (int i = 0; i < int(audio.size()); ++i) {
            if (i == 27000)
                e.event(song, {60, 0});
            audio[i] = tick();
        }
        return audio;
    };
    auto dry = render(0, 1);
    auto soft = render(0, .25f);
    VERIFY(dry[500] > .05f && std::abs(soft[500] - dry[500] * .25f) < .00001f);
    const int black[] = {61, 63, 66, 68, 70, 73, 75, 78, 80, 82, 85, 87, 90, 92, 94};
    for (int k = 0; k < 15; ++k) {
        auto wet = render(black[k], 1);
        VERIFY(e.fx == (1 << k));
        double delta = 0;
        for (size_t i = 0; i < wet.size(); ++i)
            delta += std::abs(wet[i] - dry[i]);
        VERIFY(delta > 1 && std::isfinite(delta));
        if (k >= 1 && k <= 3) {
            int period = 24000 >> (k - 1);
            VERIFY(wet[period / 4] > 0 && wet[period * 3 / 4] == 0 && wet[period + 200] > 0);
        }
        if (k >= 4 && k <= 6)
            VERIFY(std::abs(wet[(24000 >> (k - 4)) + 500] - dry[500]) < .00001f);
        if (k == 9)
            VERIFY(std::abs(wet[25000]) < .00001f);
        if (k == 10)
            VERIFY(std::abs(wet[2160 + 500] - dry[500]) < .00001f);
        if (k == 12)
            VERIFY(wet[5999] == dry[5999] && wet[6500] > dry[6500]);
        if (k == 14)
            VERIFY(wet[35000] > 0 && dry[35000] == 0);
    }
    // Trigger partway through a slice. Every burst must return to that point.
    e.event(song, {-1, 0});
    e.event(song, {60, 1});
    for (int i = 0; i < 3000; ++i)
        tick();
    e.event(song, {85, 1});
    for (int i = 0; i < 10; ++i) {
        for (int j = 0; j < 2160; ++j) {
            auto x = tick();
            if (j == 500)
                VERIFY(std::abs(x - dry[3500]) < .00001f);
        }
    }
    e.reset();
    e.event(song, {61, 1});
    e.event(song, {61, 1, -1, 16});
    e.event(song, {61, 0});
    VERIFY(e.fx == 1);
    e.event(song, {61, 0, -1, 16});
    VERIFY(!e.fx);
    settings[40] = 1;
    e.configure(settings);
    e.event(song, {63, 1});
    e.event(song, {63, 0});
    VERIFY(e.fx == 2);
    settings[40] = 0;
    settings[41] = 2;
    e.configure(settings);
    VERIFY(!e.fx);
    e.event(song, {60, 1});
    tick();
    e.event(song, {62, 1});
    e.event(song, {62, 0});
    e.event(song, {60, .5f});
    VERIFY(e.voices[0].velocity == 1 && e.voices[1].velocity == .5f);
    settings[41] = 1;
    e.configure(settings);
    VERIFY(e.voices[1].key < 0);
    settings[39] = 0;
    e.configure(settings);
    e.event(song, {62, 1});
    e.event(song, {62, 0});
    VERIFY(e.voices[0].release < 0 && e.voices[0].begin == rate);
    settings[35] = 1;
    e.configure(settings);
    for (int i = 0; i < rate + 10; ++i)
        tick();
    VERIFY(e.voices[0].pos == 10);
    e.event(song, {62, 0});
    VERIFY(e.voices[0].release == 0);
    std::cout
        << "Performance audio differences, timing, velocity, ownership, stealing and looping passed\n";
    return 0;
}
