int checkChopping() {
    using M = ChopMode;
    for (int rate : {44100, 48000, 96000}) {
        Processor owner;
        auto &p = owner.model;
        auto sample = p.sample = std::make_shared<Sample>();
        sample->rate = rate;
        int end = 4 * rate, beat = rate / 2, late = beat + rate / 50 + 7;
        sample->data.setSize(2, end);
        sample->data.clear();
        for (int at : {late, 3 * beat, 6 * beat})
            sample->data.setSample(1, at, .8f);
        Processor::Job job([](auto *) {});
        std::atomic<int> progress{};
        VERIFY(sample->analyse(&job, 0, 0, progress));
        VERIFY(std::find(sample->hits.begin(), sample->hits.end(), late) != sample->hits.end());
        ChopOptions o;
        o.method = M::transient;
        VERIFY(p.chop(o) && p.cuts[1] == late);
        o.quantize = .5;
        VERIFY(p.chop(o) && std::abs(p.cuts[1] - (late + beat) / 2) <= 1);
        o.quantize = 1;
        VERIFY(p.chop(o) && p.cuts[1] == beat);
        o.quantize = 0;
        o.method = M::beat;
        VERIFY(p.chop(o) && p.cuts.size() == 9 && p.cuts[1] == late && p.cuts[2] == 2 * beat);
        o.method = M::bar;
        VERIFY(p.chop(o) && p.cuts.size() == 3 && p.cuts[1] == 4 * beat);
        o.meter = 3;
        VERIFY(p.chop(o) && p.cuts.size() == 4 && p.cuts[1] == 3 * beat);
        o.meter = 4;
        o.method = M::grid;
        o.perBar = 8;
        VERIFY(p.chop(o) && p.cuts.size() == 17 && p.cuts[1] == beat / 2);
        o.triplet = true;
        VERIFY(p.chop(o) && p.cuts.size() == 25);
        o.method = M::bpm;
        for (int division = 1; division <= 5; division++) {
            o.division = division;
            for (bool triplet : {false, true}) {
                o.triplet = triplet;
                VERIFY(p.chop(o) && int(p.cuts.size()) == 1 + ((triplet ? 6 : 4) << (division - 1)));
                VERIFY(p.cuts.front() == 0 && p.cuts.back() == end);
            }
        }
        o.triplet = false;
        o.division = 2;
        p.offset = .125;
        VERIFY(p.chop(o) && p.cuts[1] == int(std::lround(rate * .125)));
        p.offset = 0;
        o.method = M::equal;
        o.bars = 2;
        o.perBar = 5;
        VERIFY(p.chop(o) && p.cuts.size() == 11 && p.cuts[1] == end / 10);
        o.method = M::custom;
        VERIFY(p.chop(o) && p.cuts.size() == 6);
        o.duration = .25;
        VERIFY(p.chop(o) && p.cuts.size() == 17 && p.cuts[1] == rate / 4);
        o.duration = .001;
        o.minimum = .1;
        VERIFY(p.chop(o));
        for (size_t i = 1; i < p.cuts.size(); i++)
            VERIFY(p.cuts[i] - p.cuts[i - 1] >= rate / 10);
        o.duration = 1.01;
        o.maximum = 1;
        VERIFY(p.chop(o));
        for (size_t i = 1; i < p.cuts.size(); i++) {
            int length = p.cuts[i] - p.cuts[i - 1];
            VERIFY(length >= rate / 10 && length <= rate);
        }
        auto before = p.cuts;
        o.maximum = .01;
        VERIFY(!p.chop(o) && p.cuts == before);
        o = {};
        o.method = M::smart;
        o.threshold = 10;
        VERIFY(p.chop(o) && std::find(p.cuts.begin(), p.cuts.end(), late) != p.cuts.end());
        VERIFY(sample->at(1, late) == .8f);
        VERIFY(p.snap(late + 30, 3, beat) == late);
        VERIFY(p.snap(beat + 123, 2, beat) == beat);
        if (rate != 48000)
            continue;
        sample->analysisChannel = 1;
        for (int i = 1000; i < 1200; i++)
            sample->data.setSample(1, i, i < 1100 ? .5f : -.5f);
        VERIFY(p.snap(1112, 4, beat) == 1100);
        owner.publish();
        Editor editor(owner);
        editor.timerCallback();
        auto &wave = editor.wave;
        editor.resetCuts();
        VERIFY(!wave.insertAt(0) && !wave.insertAt(end));
        VERIFY(wave.insertAt(beat) && !wave.insertAt(beat));
        wave.beginMove(1);
        wave.dragTo(beat + 100);
        wave.finishMove();
        VERIFY(p.cuts[1] == beat + 100);
        wave.history(true);
        VERIFY(p.cuts[1] == beat);
        wave.history(false);
        VERIFY(p.cuts[1] == beat + 100);
        VERIFY(!wave.eraseAt(0) && !wave.eraseAt(2) && wave.eraseAt(1));
        editor.applyChopSetting(202);
        editor.milliseconds.setValue(125, dontSendNotification);
        editor.action(1);
        VERIFY(p.cuts.size() == 33 && p.cuts[1] == 6000);
        editor.action(17);
        VERIFY(p.bank == 1 && wave.selected == 21);
        Engine engine;
        engine.prepare(rate, owner.values());
        engine.event(p, {60, 1});
        VERIFY(engine.voices[0].begin == p.cuts[21] && engine.voices[0].end == p.cuts[22]);
        editor.resetCuts();
        wave.history(true);
        VERIFY(p.bank == 1 && wave.selected == 21 && p.cuts.size() == 33);
        wave.history(false);
        VERIFY(p.cuts.size() == 2 && p.bank == 0);
        editor.applyChopSetting(2);
        editor.division.setSelectedId(3, dontSendNotification);
        VERIFY(wave.insertAt(beat / 2 + 400) && p.cuts[1] == beat / 2);
        editor.applyChopSetting(150);
        editor.applyChopSetting(4);
        editor.recall();
        VERIFY(editor.options().zero && editor.options().quantize == .5 &&
               editor.options().duration == .125);
        auto serial = encode(p);
        Project restored;
        restored.sample = sample;
        decode(restored, serial);
        VERIFY(restored.cuts == p.cuts);
    }
    std::cout << "Chopping passed: all eight modes at 44.1/48/96 kHz, timing, snapping, edits, history, "
                 "restoration and MIDI bank 2"
              << std::endl;
    return 0;
}
