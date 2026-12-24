int checkDesk(File directory) {
    TemporaryFile prefs(".xml");
    Processor fx(prefs.getFile(), true);
    fx.prepareToPlay(48000, 512);
    AudioBuffer<float> buf(2, 512);
    MidiBuffer midi;
    fx.arm(1, false, 1);
    buf.clear();
    fx.processBlock(buf, midi);
    VERIFY(fx.recording.frames == 0);
    buf.setSample(0, 100, .6f);
    fx.processBlock(buf, midi);
    VERIFY(fx.recording.frames == 412 && buf.getSample(0, 100) == .6f);
    for (int i = 0; i < 20; ++i)
        fx.processBlock(buf, midi);
    {
        SamplerFrame frame(fx);
        auto shot = frame.createComponentSnapshot(frame.getLocalBounds());
        FileOutputStream stream(File::getCurrentWorkingDirectory().getChildFile("Recorder.png"));
        VERIFY(PNGImageFormat().writeImageToStream(shot, stream));
    }
    fx.armed = false;
    fx.timerCallback();
    VERIFY(finishLoad(fx) && fx.model.sample && fx.model.sample->size() == 10652);
    VERIFY(std::abs(fx.model.sample->at(0, 0) - .6f) < .0001f);
    fx.model.sample->file.deleteFile();
    fx.load(directory.getChildFile("tone.wav"));
    VERIFY(finishLoad(fx) && fx.model.sample);
    auto original = fx.model.sample;
    fx.send({-3, 1, 100, 200});
    buf.clear();
    fx.processBlock(buf, midi);
    VERIFY(fx.previewFrame >= 100 && fx.previewFrame < 200);
    fx.editAudio(Processor::reverseRange, 0, 512, {});
    VERIFY(finishLoad(fx) && fx.model.sample != original);
    auto edited = fx.model.sample;
    VERIFY(std::abs(edited->at(0, 43) - original->at(0, 468)) < .0001f);
    fx.historyStep(true);
    VERIFY(fx.model.sample == original);
    fx.historyStep(false);
    VERIFY(fx.model.sample == edited);
    TemporaryFile save(".wav");
    fx.editAudio(Processor::saveRange, 5, 205, {}, save.getFile());
    VERIFY(finishLoad(fx));
    AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<AudioFormatReader> reader(fm.createReaderFor(save.getFile()));
    VERIFY(reader && reader->lengthInSamples == 200 && reader->bitsPerSample == 32);
    fx.editAudio(Processor::cut, 10, 110, {});
    VERIFY(finishLoad(fx) && fx.model.sample->size() == edited->size() - 100);
    auto shortened = fx.model.sample;
    fx.editAudio(Processor::paste, 10, 10, {edited, 10, 110});
    VERIFY(finishLoad(fx) && fx.model.sample->size() == edited->size());
    for (int j = 0; j < edited->size(); ++j)
        VERIFY(std::abs(edited->at(0, j) - fx.model.sample->at(0, j)) < .0001f);
    fx.model.sample->file.deleteFile();
    shortened->file.deleteFile();
    edited->file.deleteFile();
    return 0;
}
