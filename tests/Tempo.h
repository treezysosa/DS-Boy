struct TempoHost : AudioPlayHead {
    Optional<PositionInfo> getPosition() const override {
        PositionInfo pos;
        pos.setBpm(140.);
        pos.setPpqPosition(8.);
        pos.setIsPlaying(true);
        return pos;
    }
};

int checkTempo() {
    Processor::Job job([](auto *) {});
    std::atomic<int> progress{};
    for (int rate : {44100, 48000, 96000}) {
        for (double expected : {45., 73.5, 90., 92., 120., 127.3, 140., 180.}) {
            Sample sample;
            sample.rate = rate;
            double offset = .213;
            sample.data.setSize(1, int(rate * (offset + 16 * 60 / expected)));
            sample.data.clear();
            int meter = expected == 90 ? 3 : 4;
            for (int i = 0; i < 16; i++) {
                int frame = int(std::round(rate * (offset + i * 60 / expected)));
                sample.data.setSample(0, frame, i % meter == 0 ? .9f : .25f);
            }
            VERIFY(sample.analyse(&job, 0, 0, progress));
            auto r = sample.detected;
            std::cout << rate << " Hz, expected " << expected << ", estimated " << r.bpm << ", confidence "
                      << r.confidence << std::endl;
            VERIFY(r.reliable() && std::abs(r.bpm - expected) < .05);
            VERIFY(std::abs(r.firstBeat - offset) < .001 && r.meter == meter);
            if (expected == 90) {
                VERIFY(std::abs(r.alternative(-1) - 45) < .01);
                VERIFY(std::abs(r.alternative(1) - 180) < .01);
            }
        }
    }
    for (int kind : {0, 1, 2}) {
        Sample s;
        s.rate = 48000;
        s.data.setSize(1, 48000 * 6);
        s.data.clear();
        if (kind == 1)
            for (int i = 0; i < s.size(); i++)
                s.data.setSample(0, i, float(.25 * sin(i * 440 * MathConstants<double>::twoPi / 48000)));
        if (kind == 2)
            for (int t : {100, 177, 319, 354, 561})
                s.data.setSample(0, t * 480, .6f);
        VERIFY(s.analyse(&job, 0, 0, progress) && s.bpm == 0);
    }
    TapTempo taps;
    VERIFY(taps.tap(0) == 0);
    for (double t : {500., 1002., 1498., 2000.})
        taps.tap(t);
    VERIFY(std::abs(taps.tap(2250) - 120) < .1);
    VERIFY(taps.tap(6000) == 0);
    TempoHost host;
    Processor p;
    p.prepareToPlay(48000, 256);
    auto s = p.model.sample = std::make_shared<Sample>();
    s->rate = 48000;
    s->data.setSize(1, 48000 * 12);
    s->data.clear();
    for (int i = 0; i < 8; i++)
        s->data.setSample(0, i * 24000, .8f);
    for (int i = 0; i < 10; i++)
        s->data.setSample(0, 240000 + i * 32000, .8f);
    VERIFY(s->analyse(&job, 0, 0, progress));
    p.model.cuts = {0, 192000, s->size()};
    p.publish();
    Editor ed(p);
    ed.timerCallback();
    ed.sampleTempo.setValue(97.5, sendNotificationSync);
    ed.wave.setRegion(s->size() - 1, 240000);
    ed.action(2);
    VERIFY(finishLoad(p) && p.regional && std::abs(p.estimate.bpm - 90) < .01);
    VERIFY(p.model.tempo == 97.5 && p.model.offset == 0 && p.model.cuts.size() == 3);
    ed.tempoAction(1);
    VERIFY(p.model.tempo == 45);
    ed.tempoAction(3);
    VERIFY(p.model.tempo == 180);
    ed.tempoAction(2);
    VERIFY(p.model.tempo == 90);
    ed.tempoAction(4);
    VERIFY(std::abs(p.model.offset - 5) < .001);
    ed.tempoAction(8);
    VERIFY(std::abs(p.model.offset - 5.01) < .001);
    ed.tempoAction(6);
    ed.tempoAction(9);
    ed.bars.setValue(8, sendNotificationSync);
    ed.tempoAction(11);
    VERIFY(p.model.tempo == 120);
    ed.tempoAction(12);
    VERIFY(finishLoad(p) && std::abs(p.estimate.bpm - 120) < .01);
    ed.tempoAction(13);
    VERIFY(finishLoad(p) && !p.regional && !ed.wave.hasRegion());
    ed.tapAt(1000);
    ed.tapAt(1600);
    VERIFY(p.model.tempo == 100);
    p.setPlayHead(&host);
    p.set(34, 1);
    AudioBuffer<float> buffer(2, 256);
    MidiBuffer midi;
    midi.addEvent(MidiMessage::noteOn(1, 60, 1.f), 0);
    p.processBlock(buffer, midi);
    VERIFY(p.hasHostTempo && p.tempo == 140 && p.model.tempo == 100);
    VERIFY(std::abs(p.engine.voices[0].pos - 256 * 1.4) < .01);
    p.setPlayHead(nullptr);
    p.processBlock(buffer, midi);
    VERIFY(!p.hasHostTempo && p.tempo == 120 && p.model.tempo == 100);
    std::cout
        << "Tempo, meter, phase, uncertainty, selection, taps, correction and simulated host sync passed"
        << std::endl;
    return 0;
}
