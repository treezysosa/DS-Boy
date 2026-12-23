// Pump the same completion mailbox used by the processor timer, without
// depending on a host event loop in the console test.
bool finishLoad(Processor &p) {
    auto end = Time::getMillisecondCounterHiRes() + 30000;
    while (p.pool.getNumJobs() > 0) {
        if (Time::getMillisecondCounterHiRes() > end)
            return false;
        Thread::sleep(2);
    }
    p.timerCallback();
    return p.progress < 0;
}
bool createStereoFixture(File path) {
    auto stream = path.createOutputStream();
    if (!stream)
        return false;
    std::unique_ptr<AudioFormatWriter> writer(
        WavAudioFormat().createWriterFor(stream.get(), 48000, 2, 16, {}, 0));
    if (!writer)
        return false;
    stream.release();
    AudioBuffer<float> audio(2, 48000);
    audio.clear();
    for (int i = 0; i < 48000; i++)
        audio.setSample(1, i, float(.6 * sin(i * 440 * MathConstants<double>::twoPi / 48000)));
    for (int sec = 0; sec < 64; sec++)
        if (!writer->writeFromAudioSampleBuffer(audio, 0, 48000))
            return false;
    return writer->flush();
}
int checkSamples(File fixtures) {
    Processor p;
    p.prepareToPlay(48000, 512);
    Editor editor(p);
    Lab lab(p);
    auto tone = fixtures.getChildFile("tone.wav");
    TemporaryFile stereo(".wav"), missing(".flac"), bad(".wav"), collected(".tmp");
    VERIFY(createStereoFixture(stereo.getFile()));
    VERIFY(bad.getFile().replaceWithText("corrupt audio"));
    VERIFY(formatProblem(maxFrames, 2, 48000).isEmpty());
    VERIFY(formatProblem(maxFrames + 1, 2, 48000).contains("60 million"));
    VERIFY(formatProblem(128, 6, 44100).contains("stereo"));
    VERIFY(!editor.isInterestedInFileDrag({}));
    VERIFY(!editor.isInterestedInFileDrag({"C:/example.txt"}));
    VERIFY(!editor.isInterestedInFileDrag({tone.getFullPathName(), tone.getFullPathName()}));
    for (String ext : {"wav", "aiff", "ogg", "flac", "mp3"}) {
        auto f = fixtures.getChildFile("tone." + ext);
        VERIFY(editor.isInterestedInFileDrag({f.getFullPathName()}));
        editor.filesDropped({f.getFullPathName()}, 0, 0);
        VERIFY(finishLoad(p));
        lab.timerCallback();
        editor.timerCallback();
        VERIFY(p.model.sample && p.model.sample->file == f);
        VERIFY(p.model.sample->data.getNumChannels() == 1);
        VERIFY(lab.last == p.model.sample.get() && editor.last == lab.last);
        VERIFY(!p.model.sample->peaks.empty() && p.model.sample->spectrum.isValid());
    }
    auto prior = p.model.sample;
    for (auto f : {missing.getFile(), bad.getFile()}) {
        p.load(f);
        VERIFY(finishLoad(p));
        VERIFY(p.model.sample == prior);
        VERIFY(p.status.contains(f.getFileName()));
    }
    p.load(stereo.getFile());
    auto until = Time::getMillisecondCounterHiRes() + 10000;
    while (*p.loadProgress < 30 && Time::getMillisecondCounterHiRes() < until)
        Thread::sleep(1);
    VERIFY(*p.loadProgress >= 30);
    p.render = 10;
    editor.action(24);
    VERIFY(finishLoad(p) && p.model.sample == prior && !p.cancel && p.render == 10);
    p.render = -1;
    p.load(stereo.getFile());
    p.load(tone);
    VERIFY(finishLoad(p) && p.model.sample->file == tone);
    p.load(stereo.getFile());
    VERIFY(finishLoad(p));
    auto sample = p.model.sample;
    VERIFY(sample && sample->size() == 64 * 48000 && sample->analysisChannel == 1);
    VERIFY(sample->peaks.size() == 6400 && !sample->notes.empty() && sample->notes.front().key == 69);
    editor.timerCallback();
    lab.timerCallback();
    VERIFY(editor.last == lab.last && lab.last == sample.get());
    AudioBuffer<float> output(2, 512);
    MidiBuffer midi;
    editor.listen.onClick();
    p.processBlock(output, midi);
    VERIFY(p.previewing && output.getMagnitude(0, 0, 512) == 0 && output.getMagnitude(1, 0, 512) > .1);
    editor.listen.onClick();
    p.processBlock(output, midi);
    VERIFY(!p.previewing && output.getMagnitude(0, 512) == 0);
    p.findTempo(0, 96000);
    p.model.tempo = 97;
    p.model.notes = {{63, .1, .3}};
    p.model.cuts = {0, 72000, sample->size()};
    p.publish();
    VERIFY(finishLoad(p) && p.model.sample == sample && p.model.tempo == 97 && p.model.notes.size() == 1 &&
           p.model.cuts[1] == 72000);
    p.collect(collected.getFile());
    VERIFY(finishLoad(p));
    auto copy = p.model.sourceFile();
    VERIFY(copy != sample->file && copy.hasIdenticalContentTo(sample->file));
    auto saved = p.params.copyState();
    VERIFY(saved["path"].toString() == copy.getFullPathName());
    saved.setProperty("path", missing.getFile().getFullPathName(), nullptr);
    p.restored = saved;
    p.timerCallback();
    VERIFY(finishLoad(p) && !p.model.sample && p.missing.isNotEmpty());
    editor.open(stereo.getFile());
    VERIFY(finishLoad(p));
    VERIFY(p.model.sample && p.model.cuts[1] == 72000 && p.model.tempo == 97 && p.model.notes.size() == 1);
    p.load(tone);
    p.clear();
    VERIFY(finishLoad(p) && !p.model.sample);
    editor.timerCallback();
    lab.timerCallback();
    VERIFY(!editor.last && !lab.last && p.model.notes.empty());
    VERIFY(copy.deleteFile() && collected.getFile().deleteFile());
    std::cout << "Sample lifecycle passed: five imports, 64-second stereo, preview, failure, cancellation, "
                 "replacement, reanalysis, collection and relink"
              << std::endl;
    return 0;
}
