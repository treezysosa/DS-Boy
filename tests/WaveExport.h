int checkWaveExport(AudioFormatManager &formats) {
    Processor p;
    p.prepareToPlay(48000, 512);
    TemporaryFile root(".dir");
    const File dir = root.getFile();
    VERIFY(dir.createDirectory().wasOk());
    struct Cleanup {
        File path;
        ~Cleanup() { path.deleteRecursively(); }
    } cleanup{dir};
    auto sample = p.model.sample = std::make_shared<Sample>();
    sample->file = dir.getChildFile("source.wav");
    sample->rate = 48000;
    sample->data.setSize(2, 9600);
    for (int i = 0; i < 9600; ++i) {
        sample->data.setSample(0, i, i < 4800 ? .25f : -.5f);
        sample->data.setSample(1, i, i < 4800 ? .125f : -.25f);
    }
    p.model.cuts = {0, 4800, 9600};
    p.publish();
    auto open = [&](File file) {
        return std::unique_ptr<AudioFormatReader>(formats.createReaderFor(file));
    };
    const File output = dir.getChildFile("Take.wav");
    WaveExport job{p.model, p.values(), output};
    job.dry = true;
    for (int rate : {44100, 48000, 96000})
        for (int depth : {16, 24, 32})
            for (int channels : {1, 2}) {
                job.rate = rate;
                job.bits = depth;
                job.channels = channels;
                VERIFY(job.run(p) == savedWave);
                auto r = open(output);
                VERIFY(r && r->sampleRate == rate && r->bitsPerSample == unsigned(depth) &&
                       r->usesFloatingPointData == (depth == 32) && r->numChannels == unsigned(channels) &&
                       r->lengthInSamples == rate / 5);
                AudioBuffer<float> data(channels, 128);
                VERIFY(r->read(&data, 0, 128, rate / 20, true, true));
                VERIFY(std::abs(data.getSample(0, 64) - (channels == 1 ? .1875f : .25f)) < .0001f);
                if (channels == 2)
                    VERIFY(std::abs(data.getSample(1, 64) - .125f) < .0001f);
            }
    job.dry = false;
    job.rate = 48000;
    job.slice = 1;
    job.patch[14] = 0;
    job.patch[28] = .5f;
    job.patch[30] = -1;
    auto read = [&](File path, AudioBuffer<float> &audio) {
        auto r = open(path);
        if (!r)
            return false;
        audio.setSize(2, int(r->lengthInSamples));
        return r->read(&audio, 0, audio.getNumSamples(), 0, true, true);
    };
    AudioBuffer<float> audio;
    VERIFY(job.run(p) == savedWave && read(output, audio));
    VERIFY(audio.getNumSamples() == 4800 && std::abs(audio.getSample(0, 1000) + .25f) < .00001f);
    VERIFY(audio.getMagnitude(1, 0, 4800) == 0);
    job.normalize = true;
    VERIFY(job.run(p) == savedWave && read(output, audio));
    VERIFY(std::abs(audio.getMagnitude(0, 4800) - .99f) < .0001f);
    job.normalize = false;
    job.tail = true;
    job.patch[19] = .125f;
    job.patch[20] = 0;
    job.fx = 4096 | 64;
    VERIFY(job.run(p) == savedWave && read(output, audio));
    VERIFY(audio.getNumSamples() == 4800 + 6 * 48000);
    VERIFY(audio.getMagnitude(6000, 4800) > .2f && audio.getMagnitude(12000, 48000) == 0);
    job.fx = 0;
    job.tail = false;
    job.destination = sample->file;
    VERIFY(job.run(p) == badTarget && !sample->file.exists());
    job.destination = output;
    p.cancel = true;
    VERIFY(job.run(p) == cancelledWave && read(output, audio) && audio.getNumSamples() > 4800);
    p.cancel = false;
    job.slice = 99;
    VERIFY(job.run(p) == badTarget);
    job.batch = true;
    job.normalize = true;
    VERIFY(job.run(p) == savedBatch);
    auto folder = dir.getChildFile("Take slices");
    VERIFY(read(folder.getChildFile("Take-0001.wav"), audio) && audio.getSample(0, 1000) > .98f);
    VERIFY(read(folder.getChildFile("Take-0002.wav"), audio) && audio.getSample(0, 1000) < -.98f);
    // Simulate a late name collision after rendering. Never replace an existing batch.
    job.folder = folder;
    VERIFY(job.run(p) == failedWave && dir.getNumberOfChildFiles(File::findDirectories) == 1);
    job.folder = File();
    job.tail = true;
    job.song.cuts.clear();
    for (int i = 0; i <= 32; ++i)
        job.song.cuts.push_back(i * 300);
    p.render = idleWave;
    launchExport(p, job);
    auto deadline = Time::getMillisecondCounterHiRes() + 30000;
    while (p.render == 0 && Time::getMillisecondCounterHiRes() < deadline)
        Thread::sleep(1);
    p.cancel = true;
    VERIFY(finishLoad(p) && p.render == cancelledWave && !p.lastWave.exists());
    VERIFY(dir.getNumberOfChildFiles(File::findDirectories) == 1);
    Editor ed(p);
    ed.wave.selected = 1;
    p.set(7, 2);
    auto take = ed.snapshot(5);
    p.set(7, 1);
    VERIFY(take.slice == 1 && std::abs(take.patch[7] - 2.f) < .00001f);
    take.destination = output;
    launchExport(p, take);
    MidiBuffer notes;
    notes.addEvent(MidiMessage::noteOn(1, 60, 1.f), 0);
    AudioBuffer<float> live(2, 512);
    p.processBlock(live, notes);
    VERIFY(live.getMagnitude(0, 512) > .01f && finishLoad(p) && p.render == savedWave);
    VERIFY(read(output, audio) && audio.getNumSamples() == 2400);
    std::cout << "18 WAV formats, DSP, normalization, tails, batch staging, cancellation and isolated "
                 "variation passed\n";
    return 0;
}
