// Offline work uses a snapshot of the project, controls and tempo. The live
// voice pool, delay line and host playhead are never used for rendering.
enum WaveStatus {
    idleWave = -1,
    savedWave = -2,
    failedWave = -3,
    cancelledWave = -4,
    savedBatch = -5,
    badTarget = -6
};

struct WaveExport {
    Project song;
    Values patch;
    File destination;
    int slice = -2, rate = 48000, bits = 24, channels = 2, fx = 0;
    double bpm = 120;
    bool normalize = false, tail = false, dry = false, batch = false;

    File folder;
    bool valid() const {
        if (!song.sample || song.sample->size() <= 0 || !destination.hasFileExtension("wav") ||
            destination.isDirectory() ||
            (!batch && (destination == song.sourceFile() || destination == song.sample->file)))
            return false;
        if ((channels != 1 && channels != 2) || (bits != 16 && bits != 24 && bits != 32) ||
            (rate != 44100 && rate != 48000 && rate != 96000) || !std::isfinite(bpm) || bpm <= 0)
            return false;
        return batch ? song.cuts.size() > 1
                     : (slice == -2 || (slice >= 0 && slice < int(song.cuts.size()) - 1));
    }

    // Windowed sinc with a lower cutoff when downsampling original audio.
    void original(int64 frame, float *out) const {
        auto &s = *song.sample;
        double pos = frame * s.rate / rate;
        if (rate == s.rate) {
            for (int c = 0; c < 2; ++c)
                out[c] = s.at(c, int(frame));
            return;
        }
        const double bandwidth = jmin(1., rate / s.rate);
        constexpr int radius = 32;
        double sum = 0, signal[2]{};
        for (int k = jmax(0, int(pos) - radius + 1); k <= jmin(s.size() - 1, int(pos) + radius); ++k) {
            const double angle = MathConstants<double>::pi * (pos - k), t = bandwidth * angle;
            const double w = (std::abs(t) < 1.e-12 ? 1. : sin(t) / t) * (.5 + .5 * cos(angle / radius));
            sum += w;
            for (int c = 0; c < 2; ++c)
                signal[c] += s.at(c, k) * w;
        }
        for (int c = 0; c < 2; ++c)
            out[c] = float(signal[c] / sum);
    }

    bool write(Processor &owner, Engine &runner, File file, int index, int ordinal, int total) const {
        if (owner.cancel)
            return false;
        TemporaryFile temp(file);
        Values v = patch;
        v[35] = v[39] = 0;
        const int passes = normalize ? 2 : 1;
        float peak = 0;
        AudioBuffer<float> block(2, 4096);
        for (int pass = 0; pass < passes; ++pass) {
            const bool writing = pass == passes - 1;
            double length = song.sample->size(), speed = 1;
            if (!dry) {
                runner.reset();
                runner.bus.silence();
                runner.bus.seed = 123;
                runner.p = v;
                runner.fx = fx;
                runner.event(song, {60, 1, index});
                auto &voice = runner.voices[0];
                if (voice.key < 0)
                    return false;
                length = voice.end - voice.begin;
                speed = v[7] * (v[34] ? bpm / song.tempo : 1) *
                        (v[37] ? 1 : exp2((v[5] + v[6] / 100) / 12.)) * ((fx & 128) ? .5 : 1) *
                        ((fx & 256) ? 2 : 1);
            }
            const int64 body =
                jmax(int64(1), int64(std::llround(length * rate / (song.sample->rate * speed))));
            const int64 frames = body + ((tail && !dry) ? int64(rate) * 6 : 0);
            std::unique_ptr<AudioFormatWriter> writer;
            if (writing) {
                auto stream = temp.getFile().createOutputStream();
                if (!stream || stream->failedToOpen())
                    return false;
                writer.reset(WavAudioFormat().createWriterFor(stream.get(), rate, (unsigned int)channels,
                                                              bits, {}, 0));
                if (!writer)
                    return false;
                stream.release();
            }
            const float gain = writing && peak > 1.e-20f ? .99f / peak : 1.f;
            auto targets = v;
            for (int64 i = 0; i < frames; i += 4096) {
                if (owner.cancel)
                    return false;
                const int count = int(std::min<int64>(4096, frames - i));
                for (int k = 0; k < count; ++k) {
                    float x[2]{};
                    if (dry)
                        original(i + k, x);
                    else {
                        if (i + k == body) {
                            // Keep filter decay and delay feedback, stop repeats and noise.
                            runner.reset();
                            runner.p[3] = targets[3] = 0;
                        }
                        runner.frame(song, targets, bpm, x);
                    }
                    if (channels == 1)
                        x[0] = .5f * (x[0] + x[1]);
                    for (int c = 0; c < channels; ++c) {
                        if (!std::isfinite(x[c]))
                            return false;
                        if (!writing)
                            peak = jmax(peak, std::abs(x[c]));
                        else
                            block.setSample(c, k, x[c] * gain);
                    }
                }
                if (writer && !writer->writeFromAudioSampleBuffer(block, 0, count))
                    return false;
                const double done = ordinal + (pass + double(i + count) / frames) / passes;
                owner.render = jmin(99, int(100 * done / total));
            }
            if (writer && !writer->flush())
                return false;
        }
        return !owner.cancel && temp.overwriteTargetFileWithTemporary();
    }

    WaveStatus run(Processor &owner) const {
        if (!valid())
            return badTarget;
        if (owner.cancel)
            return cancelledWave;
        Engine runner;
        if (!dry)
            runner.prepare(rate, patch);
        if (!batch) {
            if (write(owner, runner, destination, slice, 0, 1))
                return savedWave;
            return owner.cancel ? cancelledWave : failedWave;
        }
        // Publish only complete batches. Clean up only our own private staging folder.
        struct Stage {
            File path;
            ~Stage() {
                if (path.isDirectory())
                    path.deleteRecursively();
            }
        };
        const auto base = destination.getFileNameWithoutExtension();
        auto staging = destination.getSiblingFile(".dsboy-" + Uuid().toString());
        if (staging.exists() || staging.createDirectory().failed())
            return failedWave;
        Stage stage{staging};
        const int total = int(song.cuts.size()) - 1;
        for (int i = 0; i < total; ++i) {
            auto file = staging.getChildFile(base + "-" + String(i + 1).paddedLeft('0', 4) + ".wav");
            if (!write(owner, runner, file, i, i, total))
                return owner.cancel ? cancelledWave : failedWave;
        }
        if (owner.cancel)
            return cancelledWave;
        auto dir = folder == File() ? destination.getSiblingFile(base + " slices").getNonexistentSibling()
                                    : folder;
        if (dir.exists())
            return failedWave;
        return staging.moveFileTo(dir) ? savedBatch : failedWave;
    }
};

bool renderWave(Processor &owner, const Project &song, Values patch, File dest, int index, int rate,
                int bits, bool norm, bool tail, double bpm, int fx, bool dry = false, int channels = 2) {
    return WaveExport{song, patch, dest, index, rate, bits, channels, fx, bpm, norm, tail, dry, false}.run(
               owner) == savedWave;
}

void launchExport(Processor &p, WaveExport request) {
    if (p.render >= 0)
        return;
    if (!request.batch && p.model.sample &&
        (request.destination == p.model.sourceFile() || request.destination == p.model.sample->file)) {
        p.render = badTarget;
        return;
    }
    p.cancel = false;
    if (request.batch)
        request.folder = request.destination
                             .getSiblingFile(request.destination.getFileNameWithoutExtension() + " slices")
                             .getNonexistentSibling();
    p.lastWave = request.batch ? request.folder : request.destination;
    p.render = 0;
    p.pool.addJob(new Processor::Job([&p, request = std::move(request)](ThreadPoolJob *) {
                      try {
                          p.render = request.run(p);
                      } catch (const std::exception &) {
                          p.render = failedWave;
                      }
                  }),
                  true);
}
bool writeMidi(const Project &s, File file, int meter = 4) {
    MidiFile midi;
    MidiMessageSequence seq;
    midi.setTicksPerQuarterNote(960);
    seq.addEvent(MidiMessage::tempoMetaEvent(int(60000000 / s.tempo)));
    seq.addEvent(MidiMessage::timeSignatureMetaEvent(meter, 4));
    for (auto n : s.notes) {
        auto on = MidiMessage::noteOn(1, n.key, (uint8)n.velocity), off = MidiMessage::noteOff(1, n.key);
        on.setTimeStamp(round(n.start * s.tempo * 16));
        off.setTimeStamp(jmax(on.getTimeStamp() + 1., round((n.start + n.length) * s.tempo * 16)));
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
