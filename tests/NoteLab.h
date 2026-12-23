int checkLab() {
    Processor p;
    Processor::Job job([](auto *) {});
    std::atomic<int> progress{};
    for (int rate : {44100, 48000, 96000}) {
        auto sample = p.model.sample = std::make_shared<Sample>();
        sample->rate = rate;
        sample->data.setSize(1, rate * 2);
        sample->data.clear();
        int keys[] = {45, 60, 69, 76};
        for (int i = 0; i < 4; ++i) {
            double f = MidiMessage::getMidiNoteInHertz(keys[i]);
            for (int n = 0; n < rate * 4 / 10; ++n) {
                double phase = MathConstants<double>::twoPi * f * n / rate;
                sample->data.setSample(0, i * rate / 2 + n, float(.28 * sin(phase) + .55 * sin(2 * phase)));
            }
        }
        VERIFY(sample->analyse(&job, 0, 0, progress));
        VERIFY(sample->spectrum.getHeight() == 96 && sample->spectrum.getWidth() == 200);
        VERIFY(sample->spectrum.getPixelAt(110, 119 - 69).getBrightness() > .4f);
        VERIFY(sample->notes.size() == 4);
        for (int i = 0; i < 4; ++i) {
            auto &n = sample->notes[i];
            VERIFY(n.key == keys[i] && n.confidence > .75 && std::abs(n.start - i * .5) < .03);
            VERIFY(n.length > .31 && n.length <= .41 && n.velocity > 50);
        }
    }
    p.model.cuts = {0, p.model.sample->size()};
    p.model.tempo = 120;
    p.publish();
    Lab lab(p);
    lab.timerCallback();
    lab.action(3);
    VERIFY(p.model.notes.size() == 4);
    lab.selected = {1, 2};
    lab.action(12);
    lab.action(14);
    VERIFY(p.model.notes.size() == 2);
    lab.action(9);
    VERIFY(p.model.notes.size() == 4);
    lab.action(10);
    lab.action(13);
    VERIFY(p.model.notes.size() == 4 && lab.selected.size() == 2 && p.model.notes[2].start == 1);
    lab.selected = {2, 3};
    lab.remember();
    lab.downKey = 60;
    lab.downX = lab.x(1);
    lab.drag = 2;
    lab.dragGroup(lab.x(.75), lab.y(62) + lab.h() + 2);
    VERIFY(p.model.notes[2].key == 62 && p.model.notes[3].key == 71);
    VERIFY(std::abs(p.model.notes[2].start - .75) < .003);
    lab.drag = -1;
    lab.action(7);
    VERIFY(p.model.notes[2].start == .75);
    lab.selected.clear();
    p.model.notes.clear();
    for (int kind = 1; kind <= 6; ++kind) {
        lab.generate(kind);
        int expectedCount[] = {3, 3, 4, 12, 8, 8};
        VERIFY(int(lab.selected.size()) == expectedCount[kind - 1]);
        lab.action(9);
        VERIFY(p.model.notes.empty());
    }
    lab.generate(4);
    VERIFY(p.model.notes[7].key == 72);
    lab.selected = {3, 4, 5};
    auto phraseTrack = lab.midiProject(2);
    VERIFY(phraseTrack.notes.size() == 3 && phraseTrack.notes[0].start == 0);
    VERIFY(lab.midiProject(3).notes.size() == 4 && lab.midiProject(1).notes.size() == 12);
    TemporaryFile file(".mid");
    VERIFY(writeMidi(phraseTrack, file.getFile(), 3));
    FileInputStream stream(file.getFile());
    MidiFile midi;
    VERIFY(midi.readFrom(stream) && midi.getTimeFormat() == 960 && midi.getNumTracks() == 1);
    int ons = 0, offs = 0;
    bool meter = false, tempo = false;
    auto track = midi.getTrack(0);
    for (int i = 0; i < track->getNumEvents(); ++i) {
        auto &msg = track->getEventPointer(i)->message;
        if (msg.isNoteOn()) {
            ++ons;
            VERIFY(msg.getTimeStamp() == 0);
        }
        if (msg.isNoteOff()) {
            ++offs;
            VERIFY(msg.getTimeStamp() == 902);
        }
        if (msg.isTimeSignatureMetaEvent()) {
            int a, b;
            msg.getTimeSignatureInfo(a, b);
            meter = a == 3 && b == 4;
        }
        if (msg.isTempoMetaEvent())
            tempo = std::abs(msg.getTempoSecondsPerQuarterNote() - .5) < .0001;
    }
    VERIFY(ons == 3 && offs == 3 && meter && tempo);

    // A 100 BPM sample playing at 140 BPM must keep A4 at 440 Hz.
    TempoHost host;
    p.setPlayHead(&host);
    p.model.tempo = 100;
    p.model.notes = {{69, .5, .35, 110}};
    lab.selected = {0};
    lab.action(5);
    lab.action(2);
    p.set(34, 1);
    p.prepareToPlay(48000, 512);
    lab.action(0);
    AudioBuffer<float> audio(2, 4800);
    MidiBuffer events;
    p.processBlock(audio, events);
    int crossings = 0;
    for (int i = 1; i < 4800; ++i)
        if (audio.getSample(0, i - 1) < 0 && audio.getSample(0, i) >= 0)
            ++crossings;
    VERIFY(crossings >= 43 && crossings <= 44);
    p.processBlock(audio, events);
    p.processBlock(audio, events);
    VERIFY(p.playing && std::abs(p.labTime.load() - .57) < .001);
    lab.action(6);
    p.processBlock(audio, events);
    VERIFY(audio.getMagnitude(0, 4800) == 0);
    lab.action(1);
    VERIFY(!p.playing && p.labTime == 0);
    p.setPlayHead(nullptr);
    std::cout << "Note Lab pitch, FFT, group editing, patterns, MIDI, synced audition and loops passed\n";
    return 0;
}
