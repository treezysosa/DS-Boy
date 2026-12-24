#include "Base.h"
#include "Palette.h"
#include "Analysis.h"
#include "SampleLoader.h"
#include "Chop.h"
#include "Controls.h"
#include "Midi.h"
#include "Controllers.h"
#include "Variations.h"
#include "Effects.h"
#include "Engine.h"
#include "State.h"

static_assert(std::atomic<Project *>::is_always_lock_free && std::atomic<float>::is_always_lock_free &&
              std::atomic<double>::is_always_lock_free && std::atomic<int>::is_always_lock_free);
struct Processor : AudioProcessor, private Timer {
    AudioProcessorValueTreeState params{*this, nullptr, "DSBoy", layout()};
    std::array<std::atomic<float> *, N> raw{};
    ThemeManager theme;
    Project model;
    Variations variations;
    // The message thread owns and retires immutable snapshots. The single audio
    // reader pins one pointer, then rechecks publication before dereferencing.
    std::vector<std::unique_ptr<Project>> snapshots;
    std::atomic<Project *> current{}, reading{};
    Engine engine;
    AbstractFifo fifo{128};
    Event queue[128];
    std::atomic<float> tempo{120}, head{}, meter[2]{};
    std::atomic<int> soundingKey{-1};
    std::atomic<unsigned long long> keys{};
    std::atomic<int> fx{}, progress{-1}, render{-1};
    std::atomic<bool> cancel{}, hostPlaying{};
    std::atomic<int> generation{};
    std::shared_ptr<std::atomic<int>> loadProgress;
    int restoredVersion = 0;
    Controllers controllers;
    File lastWave;
    String status = "Drop audio here", missing;
    ThreadPool pool{2};
    struct Job : ThreadPoolJob {
        std::function<void(ThreadPoolJob *)> work;
        Job(decltype(work) w) : ThreadPoolJob("DS BOY"), work(w) {}
        JobStatus runJob() override {
            work(this);
            return jobHasFinished;
        }
    };
    CriticalSection lock;
    std::function<void()> pending;
    ValueTree restored;
    explicit Processor(File appearance = ThemeManager::preferences())
        : AudioProcessor(BusesProperties().withOutput("Stereo", AudioChannelSet::stereo(), true)),
          theme(appearance) {
        for (int i = 0; i < N; i++)
            raw[i] = params.getRawParameterValue(controls[i].id);
        publish();
        startTimerHz(30);
    }
    ~Processor() override {
        stopTimer();
        cancel = true;
        pool.removeAllJobs(true, -1);
    }
    Values values() const {
        Values v;
        for (int i = 0; i < N; i++)
            v[i] = checkedValue(i, raw[i]->load());
        controllers.overlay(v);
        return v;
    }
    void set(int i, float value) {
        controllers.pending[i] = -1;
        auto *a = params.getParameter(controls[i].id);
        a->beginChangeGesture();
        a->setValueNotifyingHost(a->convertTo0to1(value));
        a->endChangeGesture();
    }
    void storeTempoResult() {
        auto t = params.state;
        t.setProperty("detectedBpm", estimate.bpm, nullptr);
        t.setProperty("detectedConfidence", estimate.confidence, nullptr);
        t.setProperty("detectedBeat", estimate.firstBeat, nullptr);
        t.setProperty("detectedMeter", estimate.meter, nullptr);
        t.setProperty("detectedMatches", estimate.matched, nullptr);
        t.setProperty("regional", regional, nullptr);
    }
    void publish() {
        model.bank = jlimit(0, jmax(0, (int(model.cuts.size()) - 2) / 21), model.bank);
        auto sorted = model;
        sorted.revision = ++serial;
        snapshots.push_back(std::make_unique<Project>(std::move(sorted)));
        current.store(snapshots.back().get());
        snapshots.erase(
            std::remove_if(snapshots.begin(), snapshots.end(),
                           [&](auto &p) { return p.get() != current.load() && p.get() != reading.load(); }),
            snapshots.end());
        auto t = params.state;
        t.setProperty("path", model.sample ? model.sourceFile().getFullPathName() : missing, nullptr);
        if (!model.sample && missing.isNotEmpty())
            return;
        storeTempoResult();
        t.setProperty("audioId", model.sample ? model.sample->audioId : String(), nullptr);
        t.setProperty("data", encode(model), nullptr);
        t.setProperty("tempo", model.tempo, nullptr);
        t.setProperty("offset", model.offset, nullptr);
        t.setProperty("bank", model.bank, nullptr);
    }
    void timerCallback() override {
        if (progress >= 0 && loadProgress)
            progress = loadProgress->load();
        std::function<void()> f;
        ValueTree tree;
        {
            ScopedLock l(lock);
            std::swap(f, pending);
            tree = restored;
            restored = {};
        }
        if (!tree.isValid()) {
            // Reflect coalesced MIDI moves in host automation and the UI off the audio thread.
            for (int i = 0; i < N; ++i) {
                int value = controllers.pending[i].load();
                if (value < 0)
                    continue;
                auto *param = params.getParameter(controls[i].id);
                param->beginChangeGesture();
                param->setValueNotifyingHost(param->convertTo0to1(Controllers::scaled(i, value)));
                param->endChangeGesture();
                controllers.pending[i].compare_exchange_strong(value, -1);
            }
            int id = controllers.completed.exchange(-1);
            if (Controllers::dial(id))
                status = String(controls[id].id) + " / CC " + String(controllers.number[id].load());
        }
        if (tree.isValid()) {
            clear();
            params.replaceState(tree);
            ++restoredVersion;
            controllers.restore(tree);
            String path = tree["path"].toString();
            if (path.isNotEmpty()) {
                missing = path;
                if (File::isAbsolutePath(path))
                    load(File(path), tree);
                else
                    status = "Invalid path / LOCATE original";
            }
        } else if (f)
            f();
    }
    String activity;
    TempoEstimate estimate;
    bool regional = false;
    std::atomic<bool> hasHostTempo{};

    void cancelLoad() {
        ++generation;
        progress = -1;
        loadProgress.reset();
        status = "Cancelled";
        ScopedLock l(lock);
        pending = {};
    }
    void clear() {
        past.clear();
        future.clear();
        cancelLoad();
        variations = {};
        model = {};
        estimate = {};
        regional = false;
        missing = {};
        publish();
        status = "Drop audio here";
    }
    String loadingMessage() const {
        int percent = progress.load();
        if (percent < 0)
            return status;
        auto phase = activity;
        if (phase == "Loading")
            phase = percent < 30 ? "Decoding" : percent < 99 ? "Analyzing" : "Finishing";
        return phase + " " + String(percent) + "%  /  " + status;
    }
    String tempoMessage() const {
        auto prefix = regional ? String("REGION   ") : String();
        if (estimate.bpm <= 0)
            return prefix + "NO CLEAR BPM   /   manual grid";
        return prefix + (estimate.reliable() ? "Estimate   " : "LOW CONFIDENCE   ") +
               String(estimate.bpm, 1) + " BPM   " + String(int(100 * estimate.confidence)) + "%";
    }
    using Completion = std::function<void()>;
    template <typename Task> void startJob(String phase, String filename, Task task) {
        cancelLoad();
        int token = generation.load();
        auto counter = loadProgress = std::make_shared<std::atomic<int>>(0);
        activity = phase;
        status = filename;
        progress = 0;
        pool.addJob(new Job([=](ThreadPoolJob *job) {
                        if (job->shouldExit() || generation != token)
                            return;
                        Completion done;
                        try {
                            done = task(*job, *counter, token);
                        } catch (const std::exception &) {
                            done = [this] { status = "Sample operation failed"; };
                        }
                        ScopedLock l(lock);
                        if (token != generation || job->shouldExit())
                            return;
                        pending = [=] {
                            if (token != generation)
                                return;
                            progress = -1;
                            loadProgress.reset();
                            if (done)
                                done();
                        };
                    }),
                    true);
    }
    void load(File file, ValueTree state = {}) {
        startJob("Loading", file.getFileName(),
                 [=](ThreadPoolJob &job, std::atomic<int> &count, int token) -> Completion {
                     String error;
                     auto sample = loadSample(file, job, 0, 0, count, generation, token, &error);
                     return [=] {
                         if (!sample) {
                             status = error;
                             return;
                         }
                         const auto expectedId = state["audioId"].toString();
                         if (expectedId.isNotEmpty() && expectedId != sample->audioId) {
                             status = "Different audio / LOCATE original";
                             return;
                         }
                         variations = {};
                         model = {};
                         past.clear();
                         future.clear();
                         model.sample = sample;
                         estimate = sample->detected;
                         regional = false;
                         if (state.isValid()) {
                             if (state.hasProperty("detectedBpm") && expectedId.isNotEmpty()) {
                                 estimate.bpm = jlimit(0., 600., double(state["detectedBpm"]));
                                 estimate.confidence = jlimit(0., 1., double(state["detectedConfidence"]));
                                 estimate.firstBeat =
                                     jlimit(0., sample->duration(), double(state["detectedBeat"]));
                                 estimate.meter = int(state["detectedMeter"]);
                                 estimate.matched = int(state["detectedMatches"]);
                                 regional = bool(state["regional"]);
                             }
                             decode(model, state["data"].toString());
                             model.tempo = jlimit(15., 600., double(state["tempo"]));
                             model.offset = jlimit(0., sample->duration(), double(state["offset"]));
                             model.bank = int(state["bank"]);
                         } else {
                             if (estimate.reliable())
                                 model.tempo = std::round(estimate.bpm * 10) / 10.;
                             ChopOptions initial;
                             initial.minimum = .01;
                             model.chop(initial);
                         }
                         missing = {};
                         publish();
                         status = tempoMessage();
                     };
                 });
    }
    void findTempo(int begin = 0, int end = 0) {
        auto sample = model.sample;
        if (!sample || progress >= 0)
            return;
        startJob("Finding tempo", sample->file.getFileName(),
                 [=](ThreadPoolJob &, std::atomic<int> &count, int token) -> Completion {
                     auto result =
                         estimateTempo(sample->flux, sample->hits, sample->rate, int(sample->rate / 100),
                                       begin, end, &generation, token, &count);
                     return [=] {
                         if (model.sample == sample) {
                             estimate = result;
                             regional = begin != 0 || end > 0;
                             storeTempoResult();
                             status = tempoMessage();
                         }
                     };
                 });
    }
    void collect(File folder = {}) {
        if (!model.sample || progress >= 0)
            return;
        auto source = model.sample->file;
        startJob("Collecting", source.getFileName(),
                 [=](ThreadPoolJob &job, std::atomic<int> &count, int token) -> Completion {
                     auto root = folder == File() ? File::getSpecialLocation(File::userDocumentsDirectory)
                                                        .getChildFile("DS BOY/Samples")
                                                  : folder;
                     auto dest = root.getChildFile(Uuid().toString() + "-" + source.getFileName());
                     auto failed = [this] { status = "Could not collect sample"; };
                     FileInputStream input(source);
                     if (input.failedToOpen() || root.createDirectory().failed())
                         return failed;
                     TemporaryFile temp(dest);
                     {
                         FileOutputStream output(temp.getFile());
                         if (output.failedToOpen())
                             return failed;
                         std::array<char, 65536> block;
                         auto bytes = input.getTotalLength();
                         if (bytes <= 0)
                             return failed;
                         while (input.getPosition() < bytes) {
                             if (job.shouldExit() || token != generation)
                                 return {};
                             int n = input.read(block.data(), int(block.size()));
                             if (n <= 0 || !output.write(block.data(), size_t(n)))
                                 return failed;
                             count = int(100 * input.getPosition() / bytes);
                         }
                         output.flush();
                         if (output.getStatus().failed())
                             return failed;
                     }
                     if (job.shouldExit() || token != generation)
                         return {};
                     if (!temp.overwriteTargetFileWithTemporary())
                         return failed;
                     return [=] {
                         model.collected = dest;
                         params.state.setProperty("path", dest.getFullPathName(), nullptr);
                         status = "Sample collected / save project";
                     };
                 });
    }
    void send(Event e) {
        auto w = fifo.write(1);
        if (w.blockSize1)
            queue[w.startIndex1] = e;
    }
    std::atomic<bool> previewing{};
    double previewFrame = -1;
    const Sample *audioSource = nullptr;
    std::atomic<bool> clipped[2]{};
    int clipFrames[2]{};
#include "AudioEdits.h"
    bool prepared = false;
    void prepareToPlay(double sr, int) override {
        prepared = false;
        if (!std::isfinite(sr) || sr < 1000 || sr > 768000)
            return;
        for (int c = 0; c < 2; ++c) {
            clipped[c] = false;
            meter[c] = 0;
            clipFrames[c] = 0;
        }
        previewFrame = -1;
        previewing = false;
        engine.prepare(sr, values());
        prepared = true;
    }
    void releaseResources() override { prepared = false; }
    uint64 last = 0, serial = 0;

    std::atomic<double> hostBeat{};
    std::atomic<int> hostNumerator{4}, hostDenominator{4};
    void processBlock(AudioBuffer<float> &audio, MidiBuffer &midi) override {
        ScopedNoDenormals guard;
        if (!prepared || audio.getNumChannels() < 2) {
            audio.clear();
            midi.clear();
            return;
        }
        Project *p;
        do {
            p = current.load();
            reading.store(p);
        } while (p != current.load());
        auto settings = values();
        double bpm = settings[42];
        bool validBpm = false, validPosition = false;
        hostPlaying = false;
        if (auto *ph = getPlayHead())
            if (auto pos = ph->getPosition()) {
                hostPlaying = pos->getIsPlaying();
                if (auto time = pos->getPpqPosition(); time && std::isfinite(*time)) {
                    hostBeat = *time;
                    validPosition = true;
                }
                if (auto sig = pos->getTimeSignature(); sig && sig->numerator > 0 && sig->denominator > 0) {
                    hostNumerator = sig->numerator;
                    hostDenominator = sig->denominator;
                }
                if (auto b = pos->getBpm(); b && std::isfinite(*b) && *b > 0) {
                    bpm = jlimit(15., 600., *b);
                    validBpm = true;
                }
            }
        hasHostTempo = validBpm;
        tempo = float(bpm);
        if (audioSource != p->sample.get()) {
            audioSource = p->sample.get();
            previewFrame = -1;
            engine.bus.silence();
        }
        if (p->revision != last) {
            engine.reset();
            last = p->revision;
        }
        if (hostPlaying && validPosition && settings[34] > .5)
            engine.clock = hostBeat.load() * 60 / bpm;
        engine.configure(settings);
        {
            auto r = fifo.read(fifo.getNumReady());
            r.forEach([&](int i) {
                auto e = queue[i];
                if (e.key == -3 && p->sample) {
                    previewStart = jlimit(0, p->sample->size() - 1, e.slice);
                    previewEnd = jlimit(previewStart + 1, p->sample->size(), e.source);
                    rangeLoop = e.velocity > 0;
                    previewFrame = previewStart;
                    return;
                }
                if (e.key == -2) {
                    previewStart = 0;
                    previewEnd = p->sample ? p->sample->size() : 0;
                    rangeLoop = false;
                    previewFrame = p->sample && previewFrame < 0 ? 0 : -1;
                    return;
                }
                if (e.key == -1)
                    previewFrame = -1;
                engine.event(*p, e);
            });
        }
        auto it = midi.begin();
        float peaks[2]{};
        for (int i = 0; i < audio.getNumSamples(); i++) {
            while (it != midi.end() && (*it).samplePosition <= i) {
                auto meta = *it++;
                if (meta.numBytes > 0 && meta.numBytes <= 3) {
                    auto msg = meta.getMessage();
                    if (msg.isNoteOnOrOff())
                        engine.event(*p,
                                     {msg.getNoteNumber(), msg.isNoteOn() ? msg.getFloatVelocity() : 0.f,
                                      -1, msg.getChannel()});
                    if (msg.isAllSoundOff()) {
                        previewFrame = -1;
                        engine.bus.silence();
                    }
                    if (msg.isAllNotesOff() || msg.isAllSoundOff())
                        engine.reset();
                    if (msg.isController() && msg.getControllerNumber() < 120) {
                        controllers.receive(msg.getControllerNumber(), msg.getControllerValue(), settings);
                        engine.p[8] = settings[8];
                        engine.p[9] = settings[9];
                    }
                }
            }
            float x[2]{};
            engine.frame(*p, settings, bpm, x);
            if (previewFrame >= 0 && audioSource) {
                int index = int(previewFrame);
                float gain =
                    engine.p[28] * engine.p[31] *
                    float(jmin(1., jmin(previewFrame - previewStart + 1, previewEnd - previewFrame) /
                                       (.003 * audioSource->rate)));
                for (int c = 0; c < 2; c++) {
                    float a = audioSource->at(c, index);
                    x[c] += gain * (a + float(previewFrame - index) * (audioSource->at(c, index + 1) - a));
                }
                previewFrame += audioSource->rate / engine.sr;
                if (previewFrame >= previewEnd)
                    previewFrame = rangeLoop ? previewStart + fmod(previewFrame - previewEnd,
                                                                   previewEnd - previewStart)
                                             : -1;
            }
            for (int c = 0; c < 2; c++) {
                const float sum = x[c];
                const float value = std::isfinite(sum) ? sum : 0.f;
                audio.setSample(c, i, value);
                peaks[c] = jmax(peaks[c], std::abs(value));
            }
        }
        midi.clear();
        const float fall = float(exp(-audio.getNumSamples() / (.2 * engine.sr)));
        for (int c = 0; c < 2; c++) {
            meter[c] = jmax(peaks[c], meter[c].load() * fall);
            clipFrames[c] =
                peaks[c] >= 1.f ? int(engine.sr) : jmax(0, clipFrames[c] - audio.getNumSamples());
            clipped[c] = clipFrames[c] > 0;
        }
        unsigned long long mask = 0;
        int latest = -1;
        for (auto &v : engine.voices)
            if (v.key >= 0) {
                latest = v.key;
                if (mapping(v.key) != 0)
                    mask |= 1ULL << (v.key - 60);
            }
        keys = mask;
        soundingKey = latest;
        fx = engine.fx;
        previewing = previewFrame >= 0;
        head = float(previewFrame >= 0 && audioSource ? previewFrame / audioSource->size() : engine.head);
        reading = nullptr;
    }
    bool isBusesLayoutSupported(const BusesLayout &l) const override {
        return l.inputBuses.isEmpty() && l.outputBuses.size() == 1 &&
               l.getMainOutputChannelSet() == AudioChannelSet::stereo();
    }
    void getStateInformation(MemoryBlock &b) override {
        ValueTree tree;
        {
            ScopedLock l(lock);
            if (restored.isValid())
                tree = restored.createCopy();
        }
        if (!tree.isValid()) {
            tree = params.copyState();
            controllers.save(tree);
            tree.setProperty("schema", 2, nullptr);
        }
        if (auto xml = tree.createXml())
            copyXmlToBinary(*xml, b);
    }
    bool queueState(const void *data, int size) {
        if (auto x = getXmlFromBinary(data, size)) {
            if (!x->hasTagName("DSBoy") || x->getIntAttribute("schema", 1) > 2)
                return false;
            auto tree = ValueTree::fromXml(*x);
            for (int i = 0; i < N; ++i) {
                auto node = tree.getChildWithProperty("id", String(controls[i].id));
                if (!node.isValid() && i == delayMix && !tree.hasProperty("schema")) {
                    node = ValueTree("PARAM");
                    node.setProperty("id", controls[i].id, nullptr);
                    node.setProperty("value", controls[i].init, nullptr);
                    tree.appendChild(node, nullptr);
                }
                if (!node.hasType("PARAM") || !node.hasProperty("value") ||
                    !std::isfinite(float(node["value"])))
                    return false;
            }
            ScopedLock l(lock);
            restored = tree;
            return true;
        }
        return false;
    }
    void setStateInformation(const void *data, int size) override { queueState(data, size); }
    const String getName() const override { return "DS BOY"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const String getProgramName(int) override { return {}; }
    void changeProgramName(int, const String &) override {}
    bool hasEditor() const override { return true; }
    AudioProcessorEditor *createEditor() override;
};
AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new Processor; }
#include "Export.h"
#include "Theme.h"
#include "Wave.h"
#include "PresetFiles.h"
#include "SkinPicker.h"
#include "Editor.h"
#if DS_CHECKS
#include "../tests/Checks.h"
#endif
