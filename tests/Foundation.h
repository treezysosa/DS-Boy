int testFoundation(const File &fixtures) {
    Processor::Job job([](auto *) {});
    std::atomic<int> progress{}, generation{1};
    TemporaryFile missing(".wav"), invalid(".wav"), unsupported(".txt");
    VERIFY(invalid.getFile().replaceWithText("RIFF broken file"));
    VERIFY(unsupported.getFile().replaceWithText("no audio"));
    for (auto file : {missing.getFile(), invalid.getFile(), unsupported.getFile()})
        VERIFY(!loadSample(file, job, 0, 0, progress, generation, 1));
    const auto tone = fixtures.getChildFile("tone.wav");
    VERIFY(!loadSample(tone, job, 0, 0, progress, generation, 0));
    auto sample = loadSample(tone, job, 0, 0, progress, generation, 1);
    VERIFY(sample && sample->spectrum.isValid() && sample->bpm == 0);
    Processor instrument, other;
    instrument.model.sample = sample;
    instrument.model.cuts = {0, sample->size()};
    instrument.publish();
    for (double rate : {44100., 48000., 96000.}) {
        for (int block : {32, 127, 512, 1024}) {
            instrument.prepareToPlay(rate, block);
            other.prepareToPlay(rate, block);
            AudioBuffer<float> buffer(2, block);
            MidiBuffer messages;
            messages.addEvent(MidiMessage::noteOn(1, 60, 1.f), 0);
            instrument.processBlock(buffer, messages);
            VERIFY(buffer.getMagnitude(0, block) > 0);
            for (int channel = 0; channel < 2; ++channel)
                for (int i = 0; i < block; ++i)
                    VERIFY(std::isfinite(buffer.getSample(channel, i)));
            other.processBlock(buffer, messages);
            VERIFY(buffer.getMagnitude(0, block) == 0 && !other.model.sample);
        }
    }
    std::cout << "Verified invalid inputs, stale jobs and two instances at three rates and four block sizes"
              << std::endl;
    return 0;
}
