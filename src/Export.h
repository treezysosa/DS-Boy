bool renderWave(Processor &owner, const Project &s, Values v, File file, int index, int rate, int bits,
                bool norm, bool tail, double bpm, int fx, bool dry = false, int channels = 2) {
    TemporaryFile tmp(file);
    Engine e;
    v[35] = v[39] = 0;
    e.prepare(rate, v);
    e.fx = fx;
    e.event(s, {60, 1, index});
    auto voice = e.voices[0];
    double speed = v[7] * (v[34] ? bpm / s.tempo : 1) * (v[37] ? 1 : exp2((v[5] + v[6] / 100) / 12.));
    int64 frames = int64(double(voice.end - voice.begin) * rate / (s.sample->rate * speed) *
                         ((fx & 128) ? 2 : 1) / ((fx & 256) ? 2 : 1)) +
                   (tail ? rate * 6 : 0);
    float peak = 0;
    AudioBuffer<float> block(2, 4096);
    for (int pass = norm ? 0 : 1; pass <= 1; pass++) {
        Engine runner;
        runner.prepare(rate, v);
        runner.fx = fx;
        runner.event(s, {60, 1, index});
        std::unique_ptr<AudioFormatWriter> writer;
        if (pass) {
            auto stream = tmp.getFile().createOutputStream();
            if (!stream)
                return false;
            writer.reset(
                WavAudioFormat().createWriterFor(stream.get(), rate, (unsigned int)channels, bits, {}, 0));
            if (!writer)
                return false;
            stream.release();
        }
        for (int64 i = 0; i < frames; i += 4096) {
            if (owner.cancel)
                return false;
            owner.render = int(100 * i / frames);
            int count = int(std::min<int64>(4096, frames - i));
            for (int k = 0; k < count; k++) {
                float x[2]{};
                if (dry) {
                    double pos = (i + k) * s.sample->rate / rate;
                    int a = int(pos);
                    for (int c = 0; c < 2; c++) {
                        float start = s.sample->at(c, a);
                        x[c] = start + float(pos - a) * (s.sample->at(c, a + 1) - start);
                    }
                } else
                    runner.frame(s, v, bpm, x);
                if (channels == 1)
                    x[0] = x[1] = (x[0] + x[1]) * .5f;
                for (int c = 0; c < 2; c++) {
                    if (!pass)
                        peak = jmax(peak, std::abs(x[c]));
                    block.setSample(c, k, x[c] * (pass && peak > 0 ? .99f / peak : 1));
                }
            }
            if (writer && !writer->writeFromAudioSampleBuffer(block, 0, count))
                return false;
        }
        if (writer && !writer->flush())
            return false;
    }
    return tmp.overwriteTargetFileWithTemporary();
}
bool writeMidi(Project s, File file) {
    MidiFile midi;
    MidiMessageSequence seq;
    midi.setTicksPerQuarterNote(960);
    seq.addEvent(MidiMessage::tempoMetaEvent(int(60000000 / s.tempo)));
    for (auto n : s.notes) {
        auto on = MidiMessage::noteOn(1, n.key, (uint8)n.velocity), off = MidiMessage::noteOff(1, n.key);
        on.setTimeStamp(n.start * s.tempo * 16);
        off.setTimeStamp((n.start + n.length) * s.tempo * 16);
        seq.addEvent(on);
        seq.addEvent(off);
    }
    midi.addTrack(seq);
    TemporaryFile tmp(file);
    {
        auto out = tmp.getFile().createOutputStream();
        if (!out || !midi.writeTo(*out, 0))
            return false;
    }
    return tmp.overwriteTargetFileWithTemporary();
}
