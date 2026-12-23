int checkPlayback() {
    Values v{};
    for (int i = 0; i < N; ++i)
        v[i] = controls[i].init;
    v[14] = 0;
    v[33] = v[34] = v[37] = 1;
    Engine e;
    Project song;
    song.sample = std::make_shared<Sample>();
    auto &s = *song.sample;
    s.rate = 48000;
    s.data.setSize(2, 96000);
    song.cuts = {0, 24000, 96000};
    song.tempo = 100;
    for (int i = 0; i < s.size(); ++i) {
        const float x = float(.5 * sin(440 * MathConstants<double>::twoPi * i / s.rate));
        s.data.setSample(0, i, x);
        s.data.setSample(1, i, -x);
    }
    for (int rate : {44100, 48000, 96000}) {
        for (int key : {48, 60, 72}) {
            for (double bpm : {75., 140.}) {
                v[38] = key == 48 ? 1.f : 0.f;
                e.prepare(rate, v);
                e.event(song, {key, 1});
                const double seconds = 2 * song.tempo / bpm;
                int crossings = 0, first = -1, last = -1, frames = 0;
                float prior = 0;
                while (e.voices[0].key >= 0 && frames < rate * 3) {
                    float x[2]{};
                    e.frame(song, v, bpm, x);
                    VERIFY(std::isfinite(x[0]) && std::abs(x[0] + x[1]) < .00001);
                    if (frames > rate / 10 && frames < (seconds - .15) * rate && prior < 0 && x[0] >= 0) {
                        if (first < 0)
                            first = frames;
                        last = frames;
                        ++crossings;
                    }
                    prior = x[0];
                    ++frames;
                }
                const double frequency = double(crossings - 1) * rate / (last - first);
                std::cout << rate << " Hz key " << key << " at " << bpm << " BPM measured " << frequency
                          << " Hz\n";
                VERIFY(std::abs(frequency - 440 * exp2((key - 60) / 12.)) < 1.);
                VERIFY(std::abs(frames - seconds * rate) < 5);
            }
        }
    }
    v[33] = v[34] = v[38] = 0;
    v[35] = 1;
    v[8] = .25f;
    v[9] = .75f;
    e.prepare(48000, v);
    e.event(song, {60, 1});
    for (int i = 0; i < 12010; ++i) {
        float x[2]{};
        e.frame(song, v, 120, x);
    }
    VERIFY(e.voices[0].begin == 6000 && e.voices[0].end == 18000 && e.voices[0].pos == 10);
    e.reset();
    e.event(song, {60, 1, 0, variationSource});
    for (int i = 0; i < 12010; ++i) {
        float x[2]{};
        e.frame(song, v, 120, x);
    }
    VERIFY(e.voices[0].key < 0);
    return 0;
}

int checkVariations() {
    Processor p;
    p.prepareToPlay(48000, 512);
    p.model.sample = std::make_shared<Sample>();
    p.model.sample->data.setSize(1, 48000);
    p.model.sample->data.clear();
    p.model.cuts = {0, 24000, 48000};
    p.publish();
    const auto cuts = p.model.cuts;
    const auto original = p.values();
    Random seed(115);
    auto &bank = p.variations;
    bank.generate(original, seed);
    auto first = bank.takes;
    {
        Editor editor(p);
        for (int i = 0; i < 12; ++i) {
            for (int j = 0; j < i; ++j)
                VERIFY(first[i] != first[j]);
            editor.chooseTake(i + 1);
            VERIFY(bank.selected == i);
            for (int id : Variations::ids)
                VERIFY(std::abs(p.values()[id] - first[i][id]) < .01f);
        }
        editor.chooseTake(14);
        VERIFY(bank.active && bank.takes != first);
    }
    p.set(30, .5f);
    Editor reopened(p);
    reopened.chooseTake(15);
    VERIFY(!bank.active && p.model.cuts == cuts);
    for (int id : Variations::ids)
        VERIFY(std::abs(p.values()[id] - original[id]) < .01f);
    VERIFY(std::abs(p.values()[30] - .5f) < .001f);
    bank.generate(p.values(), seed);
    reopened.chooseTake(2);
    auto kept = p.values();
    reopened.chooseTake(13);
    VERIFY(!bank.active && p.values() == kept);
    std::cout << "Variation previews, regeneration, editor reopen, restore and keep passed\n";
    return 0;
}
