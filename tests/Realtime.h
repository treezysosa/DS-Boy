int checkRealtime(const Project &project) {
    TemporaryFile prefs(".xml");
    Processor a(prefs.getFile()), b(prefs.getFile());
    for (auto *proc : {&a, &b}) {
        proc->model = project;
        proc->publish();
        proc->set(35, 1);
    }
    for (int rate : {44100, 48000, 96000})
        for (int size : {32, 64, 127, 256, 512, 1024}) {
            AudioBuffer<float> audio(2, size), other(2, size);
            MidiBuffer ma, mb;
            a.prepareToPlay(rate, size);
            b.prepareToPlay(rate, size);
            ma.addEvent(MidiMessage::noteOn(1, 60, 1.f), 0);
            double elapsed = 0;
            float peak = 0;
            int blocks = rate / size;
            for (int block = 0; block < blocks; ++block) {
                if (block == 1)
                    mb.addEvent(MidiMessage::noteOn(1, 60, .5f), 0);
                double start = Time::getMillisecondCounterHiRes();
                a.processBlock(audio, ma);
                b.processBlock(other, mb);
                elapsed += Time::getMillisecondCounterHiRes() - start;
                ma.clear();
                mb.clear();
                if (!block)
                    VERIFY(other.getMagnitude(0, size) == 0);
                peak = jmax(peak, other.getMagnitude(0, size));
                for (int ch = 0; ch < 2; ++ch)
                    for (int n = 0; n < size; ++n)
                        VERIFY(std::isfinite(audio.getSample(ch, n)) && std::isfinite(other.getSample(ch, n)));
            }
            VERIFY(peak > .01f && a.keys != 0 && b.keys != 0);
            std::cout << "Dual render Hz/frames/ms " << rate << " " << size << " " << elapsed << std::endl;
        }
    return 0;
}
