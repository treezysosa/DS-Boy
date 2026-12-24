// Included in Processor. Only the message thread owns history and swaps takes.
struct Clip {
    std::shared_ptr<Sample> audio;
    int start = 0, end = 0;
};
Clip clipboard;
std::vector<Project> past, future;
enum Edit {
    crop,
    cut,
    paste,
    reverseRange,
    normalizeRange,
    fadeIn,
    fadeOut,
    silenceRange,
    removeDC,
    amplify,
    attenuate,
    take,
    appendTake,
    saveRange
};
struct Recording {
    std::shared_ptr<Sample> audio;
    std::atomic<int> frames{0};
    bool append = false, triggered = false;
    int mode = 0;
};
Recording recording;
std::atomic<bool> armed{}, writing{};
std::atomic<double> deviceRate{};
bool rangeLoop = false;
int previewStart = 0, previewEnd = 0;

void arm(int mode, bool append, int seconds) {
    double rate = deviceRate.load();
    if (!mixer)
        return;
    if (recording.audio || progress >= 0 || rate < 8000 || rate > 384000)
        return;
    if (append && model.sample && model.sample->rate != rate) {
        status = "Append requires matching sample rates";
        return;
    }
    auto audio = std::make_shared<Sample>();
    audio->rate = rate;
    audio->data.setSize(2, int(rate * seconds));
    recording.audio = audio;
    recording.frames = 0;
    recording.mode = mode;
    recording.append = append && model.sample != nullptr;
    recording.triggered = false;
    armed = true;
}
void captureInput(const AudioBuffer<float> &input, bool transport) {
    if (!armed)
        return;
    writing = true;
    if (armed) {
        auto &s = *recording.audio;
        int pos = recording.frames.load();
        if (s.rate != engine.sr)
            armed = false;
        for (int i = 0; i < input.getNumSamples() && armed; ++i) {
            float l = input.getSample(0, i), r = input.getSample(1, i);
            if (!recording.triggered) {
                if (recording.mode == 1 && jmax(std::abs(l), std::abs(r)) < .001f)
                    continue;
                if (recording.mode == 2 && !transport)
                    continue;
                recording.triggered = true;
            }
            s.data.setSample(0, pos, l);
            s.data.setSample(1, pos++, r);
            if (pos >= s.size())
                armed = false;
        }
        recording.frames = pos;
    }
    writing = false;
}
void finishRecording() {
    if (armed || writing || !recording.audio)
        return;
    auto audio = std::move(recording.audio);
    int n = recording.frames.load();
    if (n == 0) {
        status = "No input recorded";
        return;
    }
    editAudio(recording.append ? appendTake : take, 0, 0, {audio, 0, n});
}
void historyStep(bool backwards) {
    auto &from = backwards ? past : future;
    auto &to = backwards ? future : past;
    if (from.empty() || progress >= 0 || recording.audio)
        return;
    to.push_back(model);
    model = std::move(from.back());
    from.pop_back();
    estimate = model.sample ? model.sample->detected : TempoEstimate{};
    regional = false;
    playing = false;
    labTime = 0;
    variations = {};
    publish();
    status = backwards ? "Undo" : "Redo";
}
static bool writeEdit(File dest, const AudioBuffer<float> &data, double rate) {
    TemporaryFile temp(dest);
    auto stream = temp.getFile().createOutputStream();
    if (!stream)
        return false;
    std::unique_ptr<AudioFormatWriter> writer(
        WavAudioFormat().createWriterFor(stream.get(), rate, unsigned(data.getNumChannels()), 32, {}, 0));
    if (!writer)
        return false;
    stream.release();
    if (!writer->writeFromAudioSampleBuffer(data, 0, data.getNumSamples()) || !writer->flush())
        return false;
    writer.reset();
    return temp.overwriteTargetFileWithTemporary();
}
void editAudio(Edit op, int a, int b, Clip clip, File target = {}) {
    auto s = model.sample;
    if (progress >= 0 || recording.audio || (!s && op != take))
        return;
    int n = s ? s->size() : 0;
    if (op == appendTake)
        a = b = n;
    if (op == take)
        a = 0, b = n;
    if (a < 0 || b > n || a > b)
        return;
    bool insert = op == paste || op == take || op == appendTake;
    if (insert && (!clip.audio || (op != take && s->rate != clip.audio->rate))) {
        status = "Copy audio first / match sample rates";
        return;
    }
    bool trim = op == crop || op == saveRange;
    int added = insert ? clip.end - clip.start : 0;
    int length = trim ? b - a : (insert || op == cut) ? n - (b - a) + added : n;
    if (length < 1 || length > maxFrames || (!insert && a == b)) {
        status = "Invalid edit length";
        return;
    }
    if (op == saveRange && (target == s->file || target == model.sourceFile())) {
        status = "Choose a new filename";
        return;
    }
    startJob(
        "Editing", "Waveform", [=](ThreadPoolJob &job, std::atomic<int> &count, int token) -> Completion {
            int channels = op == take ? 2 : s->data.getNumChannels();
            if (insert)
                channels = jmax(channels, clip.audio->data.getNumChannels());
            double rate = op == take ? clip.audio->rate : s->rate;
            AudioBuffer<float> out(channels, length);
            float peak = op == normalizeRange ? s->data.getMagnitude(a, b - a) : 1.f;
            for (int c = 0; c < channels; ++c) {
                if (generation != token || job.shouldExit())
                    return {};
                auto copy = [&](int dest, const Sample &src, int begin, int len) {
                    if (len > 0)
                        out.copyFrom(c, dest, src.data, jmin(c, src.data.getNumChannels() - 1), begin, len);
                };
                if (trim)
                    copy(0, *s, a, b - a);
                else if (insert || op == cut) {
                    if (a)
                        copy(0, *s, 0, a);
                    if (added)
                        copy(a, *clip.audio, clip.start, added);
                    if (n > b)
                        copy(a + added, *s, b, n - b);
                } else {
                    copy(0, *s, 0, n);
                    auto *x = out.getWritePointer(c);
                    if (op == reverseRange)
                        std::reverse(x + a, x + b);
                    if (op == silenceRange)
                        out.clear(c, a, b - a);
                    if (op == normalizeRange && peak > 1.e-9f)
                        out.applyGain(c, a, b - a, .99f / peak);
                    if (op == amplify || op == attenuate)
                        out.applyGain(c, a, b - a, op == amplify ? 1.41254f : .707946f);
                    if (op == fadeIn || op == fadeOut)
                        for (int i = a; i < b; ++i)
                            x[i] *= float(op == fadeIn ? i - a : b - 1 - i) / jmax(1, b - a - 1);
                    if (op == removeDC) {
                        double mean = 0;
                        for (int i = a; i < b; ++i)
                            mean += x[i];
                        for (int i = a; i < b; ++i)
                            x[i] -= float(mean / (b - a));
                    }
                }
            }
            auto dest = target;
            if (op != saveRange) {
                auto dir =
                    File::getSpecialLocation(File::userDocumentsDirectory).getChildFile("DS BOY/Edits");
                if (dir.createDirectory().failed())
                    return [this] { status = "Cannot create Edits folder"; };
                dest = dir.getChildFile("Take-" + Uuid().toString() + ".wav");
            }
            if (generation != token || job.shouldExit())
                return {};
            if (!writeEdit(dest, out, rate))
                return [this] { status = "WAV write failed"; };
            if (op == saveRange)
                return [=] { status = "Saved " + dest.getFileName(); };
            auto next = loadSample(dest, job, 0, 0, count, generation, token);
            return [=] {
                if (!next || model.sample != s) {
                    status = "Edit could not be applied";
                    return;
                }
                past.push_back(model);
                future.clear();
                int64 budget = 0;
                for (auto it = past.rbegin(); it != past.rend(); ++it) {
                    if (it->sample)
                        budget += it->sample->size() * it->sample->data.getNumChannels();
                    if (budget > 32000000 && it != past.rbegin()) {
                        past.erase(past.begin(), it.base());
                        break;
                    }
                }
                if (past.size() > 16)
                    past.erase(past.begin());
                bool reset = length != n || op == take;
                if (reset)
                    model = {};
                model.sample = next;
                model.collected = {};
                estimate = next->detected;
                regional = false;
                if (reset) {
                    if (estimate.reliable())
                        model.tempo = estimate.bpm;
                    model.cuts = {0, length};
                }
                playing = false;
                labTime = 0;
                preview.clear();
                variations = {};
                missing = {};
                publish();
                status = "Edit saved in Documents / DS BOY / Edits";
            };
        });
}
