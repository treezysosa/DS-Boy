#include "Base.h"
#include "Analysis.h"
#include "Chop.h"
#include "Controls.h"
#include "Midi.h"
#include "Effects.h"
#include "Engine.h"
#include "State.h"

struct Processor : AudioProcessor, private Timer {
    AudioProcessorValueTreeState params{*this, nullptr, "DSBoy", layout()};
    std::array<std::atomic<float> *, N> raw{};
    Project model;
    std::vector<std::unique_ptr<Project>> snapshots;
    std::atomic<Project *> current{}, reading{};
    Engine engine;
    AbstractFifo fifo{128};
    Event queue[128];
    std::atomic<float> tempo{120}, head{}, meter[2]{};
    std::atomic<int> active{}, fx{}, progress{-1}, render{-1};
    std::atomic<bool> cancel{}, playing{}, hostPlaying{};
    std::atomic<double> labTime{};
    std::atomic<int> sound{1}, audition{-1};
    std::atomic<bool> labLoop{};
    std::atomic<int> generation{};
    int restoredVersion = 0;
    std::atomic<int> learned{1};
    std::atomic<bool> learn{};
    File lastWave, lastMidi;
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
    Processor() : AudioProcessor(BusesProperties().withOutput("Stereo", AudioChannelSet::stereo(), true)) {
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
            v[i] = raw[i]->load();
        return v;
    }
    void set(int i, float value) {
        auto *a = params.getParameter(controls[i].id);
        a->beginChangeGesture();
        a->setValueNotifyingHost(a->convertTo0to1(value));
        a->endChangeGesture();
    }
    std::vector<Note> preview;
    void publish(bool auditionSelection = false) {
        model.bank = jlimit(0, jmax(0, (int(model.cuts.size()) - 2) / 21), model.bank);
        auto sorted = model;
        if (auditionSelection && !preview.empty())
            sorted.notes = preview;
        sorted.revision = ++serial;
        std::sort(sorted.notes.begin(), sorted.notes.end(),
                  [](auto a, auto b) { return a.start < b.start; });
        snapshots.push_back(std::make_unique<Project>(std::move(sorted)));
        current.store(snapshots.back().get());
        snapshots.erase(
            std::remove_if(snapshots.begin(), snapshots.end(),
                           [&](auto &p) { return p.get() != current.load() && p.get() != reading.load(); }),
            snapshots.end());
        auto t = params.state;
        t.setProperty("path", model.sample ? model.sample->file.getFullPathName() : missing, nullptr);
        t.setProperty("data", encode(model), nullptr);
        t.setProperty("tempo", model.tempo, nullptr);
        t.setProperty("offset", model.offset, nullptr);
        t.setProperty("bank", model.bank, nullptr);
    }
    void timerCallback() override {
        std::function<void()> f;
        ValueTree tree;
        {
            ScopedLock l(lock);
            std::swap(f, pending);
            tree = restored;
            restored = {};
        }
        if (int(params.state.getProperty("cc", 1)) != learned.load())
            params.state.setProperty("cc", learned.load(), nullptr);
        if (tree.isValid()) {
            clear();
            params.replaceState(tree);
            ++restoredVersion;
            learned = int(tree.getProperty("cc", 1));
            String path = tree["path"].toString();
            if (path.isNotEmpty()) {
                missing = path;
                load(File(path), tree);
            }
        } else if (f)
            f();
    }
    void clear() {
        ++generation;
        progress = -1;
        playing = false;
        model = {};
        missing = {};
        publish();
        status = "Drop audio here";
    }
    void load(File file, ValueTree state = {}, int begin = 0, int end = 0) {
        int token = ++generation;
        progress = 0;
        status = "Reading " + file.getFileName();
        pool.addJob(new Job([=](ThreadPoolJob *job) {
                        AudioFormatManager formats;
                        formats.registerBasicFormats();
                        std::unique_ptr<AudioFormatReader> reader(formats.createReaderFor(file));
                        auto sample = std::make_shared<Sample>();
                        sample->file = file;
                        bool ok = reader && reader->lengthInSamples > 0 &&
                                  reader->lengthInSamples <= 60000000 && reader->numChannels <= 2 &&
                                  reader->numChannels > 0 && reader->sampleRate >= 8000 &&
                                  reader->sampleRate <= 384000;
                        if (ok) {
                            sample->rate = reader->sampleRate;
                            sample->data.setSize(int(reader->numChannels), int(reader->lengthInSamples));
                            ok = reader->read(&sample->data, 0, sample->size(), 0, true, true);
                            if (ok && generation == token)
                                ok = sample->analyse(job, begin, end, progress, &generation, token);
                        }
                        ScopedLock l(lock);
                        if (token != generation)
                            return;
                        pending = [=] {
                            if (token != generation)
                                return;
                            progress = -1;
                            if (!ok) {
                                status = "Missing / unsupported file or over 60M frames. LOAD to locate.";
                                return;
                            }
                            playing = false;
                            model = {};
                            model.sample = sample;
                            if (state.isValid()) {
                                decode(model, state["data"].toString());
                                model.tempo = jlimit(15., 600., double(state["tempo"]));
                                model.offset = jlimit(0., sample->duration(), double(state["offset"]));
                                model.bank = int(state["bank"]);
                            } else {
                                if (sample->confidence > .55 && sample->bpm > 0)
                                    model.tempo = sample->bpm;
                                model.chop(5, 16, 1, .01, 0, 0, 1);
                            }
                            missing = {};
                            publish();
                            status = sample->bpm > 0 ? String(sample->confidence < .55 ? "LOW CONFIDENCE  "
                                                                                       : "Estimate  ") +
                                                           String(sample->bpm, 1) + " BPM   " +
                                                           String(int(100 * sample->confidence)) + "%"
                                                     : "NO CLEAR BPM   /   manual grid";
                        };
                    }),
                    true);
    }
    void send(Event e) {
        auto w = fifo.write(1);
        if (w.blockSize1)
            queue[w.startIndex1] = e;
    }
    void prepareToPlay(double sr, int) override { engine.prepare(sr, values()); }
    void releaseResources() override {}
    uint64 last = 0, serial = 0;
    std::array<const Note *, 32> sounding{};
    size_t nextNote = 0;
    double expected = -1;
    float controller = -1, priorCutoff = -1;
    std::atomic<double> hostBeat{};
    std::atomic<int> hostNumerator{4}, hostDenominator{4};
    double pianoAge = 0;
    int piano = -1;
    float synth(int key, double t) {
        if (!sound.load())
            return 0;
        double a = t * MidiMessage::getMidiNoteInHertz(key) * MathConstants<double>::twoPi;
        return float(.12 * jmin(1., t * 200) *
                     (sound == 1 ? (sin(a) + .35 * sin(2.002 * a) + .15 * sin(3 * a)) * exp(-4 * t)
                                 : sin(a) + .2 * sin(3 * a)));
    }
    void processBlock(AudioBuffer<float> &audio, MidiBuffer &midi) override {
        ScopedNoDenormals guard;
        audio.clear();
        Project *p;
        do {
            p = current.load();
            reading.store(p);
        } while (p != current.load());
        auto settings = values();
        double bpm = settings[42];
        if (auto *ph = getPlayHead())
            if (auto pos = ph->getPosition()) {
                hostPlaying = pos->getIsPlaying();
                if (auto time = pos->getPpqPosition())
                    hostBeat = *time;
                if (auto sig = pos->getTimeSignature()) {
                    hostNumerator = sig->numerator;
                    hostDenominator = sig->denominator;
                }
                if (auto b = pos->getBpm())
                    bpm = jlimit(15., 600., *b);
            }
        tempo = float(bpm);
        if (settings[10] != priorCutoff) {
            priorCutoff = settings[10];
            controller = -1;
        }
        if (controller >= 0)
            settings[10] = controller;
        if (p->revision != last) {
            expected = -1;
            engine.reset();
            last = p->revision;
        }
        if (hostPlaying && settings[34] > .5)
            engine.clock = hostBeat.load() * 60 / bpm;
        if (settings[33] > .5)
            engine.fx = 0;
        for (int i = 33; i < N; i++)
            engine.p[i] = settings[i];
        {
            auto r = fifo.read(fifo.getNumReady());
            r.forEach([&](int i) { engine.event(*p, queue[i]); });
        }
        int a = audition.exchange(-1);
        if (a >= 0) {
            piano = a;
            pianoAge = 0;
        }
        auto it = midi.begin();
        float peaks[2]{};
        double t = labTime.load();
        bool run = playing.load();
        for (int i = 0; i < audio.getNumSamples(); i++) {
            while (it != midi.end() && (*it).samplePosition <= i) {
                auto meta = *it++;
                if (meta.numBytes > 0 && meta.numBytes <= 3) {
                    auto msg = meta.getMessage();
                    if (msg.isNoteOnOrOff())
                        engine.event(*p,
                                     {msg.getNoteNumber(), msg.isNoteOn() ? msg.getFloatVelocity() : 0.f});
                    if (msg.isAllNotesOff() || msg.isAllSoundOff())
                        engine.reset();
                    if (msg.isController() && msg.getControllerNumber() < 120 && learn.exchange(false))
                        learned = msg.getControllerNumber();
                    if (msg.isController() && msg.getControllerNumber() == learned)
                        controller = settings[10] = 30 + 19970 * msg.getControllerValue() / 127.f;
                }
            }
            float x[2]{};
            engine.frame(*p, settings, bpm, x);
            float y = 0;
            if (piano >= 0) {
                y = synth(piano, pianoAge);
                pianoAge += 1 / engine.sr;
                if (pianoAge > .6)
                    piano = -1;
            }
            if (run && p->sample) {
                if (expected != t) {
                    sounding.fill(nullptr);
                    auto first =
                        std::lower_bound(p->notes.begin(), p->notes.end(), t,
                                         [](const Note &n, double time) { return n.start < time; });
                    nextNote = size_t(first - p->notes.begin());
                    nextNote = nextNote > 32 ? nextNote - 32 : 0;
                }
                for (int budget = 64;
                     budget > 0 && nextNote < p->notes.size() && p->notes[nextNote].start <= t; --budget) {
                    auto &n = p->notes[nextNote++];
                    if (n.start + n.length <= t)
                        continue;
                    auto it = std::find(sounding.begin(), sounding.end(), nullptr);
                    if (it != sounding.end())
                        *it = &n;
                }
                for (auto &n : sounding)
                    if (n) {
                        if (t >= n->start + n->length)
                            n = nullptr;
                        else
                            y += synth(n->key, t - n->start) * n->velocity / 127.f *
                                 float(jmin(1., (n->start + n->length - t) * 200));
                    }
                t += (settings[34] > .5 ? bpm / p->tempo : 1) / engine.sr;
                expected = t;
                if (t >= p->sample->duration()) {
                    t = 0;
                    if (!labLoop) {
                        run = false;
                        playing = false;
                    }
                }
            }
            for (int c = 0; c < 2; c++) {
                audio.setSample(c, i, x[c] + y);
                peaks[c] = jmax(peaks[c], std::abs(x[c] + y));
            }
        }
        midi.clear();
        if (run)
            labTime = t;
        for (int c = 0; c < 2; c++)
            meter[c] = jmax(peaks[c], meter[c].load() * .94f);
        int mask = 0;
        for (auto &v : engine.voices)
            if (mapping(v.key) > 0)
                mask |= 1 << (mapping(v.key) - 1);
        active = mask;
        fx = engine.fx;
        head = float(engine.head);
        reading = nullptr;
    }
    bool isBusesLayoutSupported(const BusesLayout &l) const override {
        return l.getMainOutputChannelSet() == AudioChannelSet::stereo();
    }
    void getStateInformation(MemoryBlock &b) override {
        if (auto xml = params.copyState().createXml())
            copyXmlToBinary(*xml, b);
    }
    void setStateInformation(const void *data, int size) override {
        if (auto x = getXmlFromBinary(data, size))
            if (x->hasTagName("DSBoy")) {
                ScopedLock l(lock);
                restored = ValueTree::fromXml(*x);
            }
    }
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
#include "Lab.h"
#include "Editor.h"
#if DS_CHECKS
#include "../tests/Checks.h"
#endif
