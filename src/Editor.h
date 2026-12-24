#include "WaveDesk.h"
struct Editor : Component, Surface, FileDragAndDropTarget, private Timer {
    Skin skin{p.theme, *this};
    WaveDesk desk{p};
    TextButton deskButton{"WAVE EDITOR"};
    SkinButton appearance{p.theme};
    SkinPicker picker{p.theme};
    int version = -1;
    TextButton chopSetup{"CHOP SETUP"};
    Slider milliseconds;
    bool useDuration = false;
    int quantize = 0;
    ChopOptions options() const {
        ChopOptions o;
        o.method = ChopMode(mode.getSelectedId());
        o.bars = int(bars.getValue());
        o.perBar = int(slices.getValue());
        o.minimum = minimum;
        o.maximum = maximum;
        o.threshold = threshold;
        o.snap = wave.snap;
        o.zero = wave.zero;
        o.quantize = quantize * .01;
        o.duration = useDuration ? milliseconds.getValue() * .001 : 0;
        o.meter = beats;
        o.division = division.getSelectedId();
        o.triplet = p.raw[36]->load() > .5f;
        return o;
    }
    void showDuration() {
        bool duration = mode.getSelectedId() == 7 && useDuration;
        milliseconds.setVisible(duration);
        slices.setVisible(!duration);
        repaint();
    }
    void chopMenu() {
        PopupMenu menu, timing, custom, snapMenu, sensitivity, spacing, limit;
        for (int amount : {0, 25, 50, 75, 100})
            timing.addItem(100 + amount,
                           amount == 0 ? String("Preserve original timing")
                                       : String(amount) + "% toward division",
                           true, wave.snap == 1 && amount == quantize);
        custom.addItem(201, "Number of slices", true, !useDuration);
        custom.addItem(202, "Duration in milliseconds", true, useDuration);
        snapMenu.addItem(1, "Free", true, wave.snap == 1);
        snapMenu.addItem(2, "Musical division", true, wave.snap == 2);
        snapMenu.addItem(3, "Nearest transient", true, wave.snap == 3);
        snapMenu.addSeparator();
        snapMenu.addItem(4, "Finish at zero crossing", true, wave.zero);
        for (int level : {25, 80, 220})
            sensitivity.addItem(300 + level,
                                level == 25   ? "High"
                                : level == 80 ? "Medium"
                                              : "Low",
                                true, int(std::round(threshold * 1000)) == level);
        for (int ms : {1, 10, 20, 40, 60, 100, 150, 200})
            spacing.addItem(600 + ms, String(ms) + " ms", true, int(std::round(minimum * 1000)) == ms);
        for (int ms : {0, 500, 1000, 2000, 4000, 8000})
            limit.addItem(1000 + ms, ms ? String(ms) + " ms" : String("Unlimited"), true,
                          int(std::round(maximum * 1000)) == ms);
        menu.addSubMenu("Custom chop", custom);
        menu.addSubMenu("Quantization", timing);
        menu.addSubMenu("Snap", snapMenu);
        menu.addSubMenu("Transient sensitivity", sensitivity);
        menu.addSubMenu("Minimum length", spacing);
        menu.addSubMenu("Maximum length", limit);
        menu.addSeparator();
        menu.addItem(5, "Reset chops", p.model.sample != nullptr);
        menu.showMenuAsync(PopupMenu::Options().withTargetComponent(&chopSetup),
                           [safe = Component::SafePointer<Editor>(this)](int id) {
                               if (safe && id)
                                   safe->applyChopSetting(id);
                           });
    }
    void applyChopSetting(int id) {
        if (id <= 3) {
            wave.snap = id;
            quantize = 0;
        } else if (id == 4)
            wave.zero = !wave.zero;
        else if (id == 5)
            resetCuts();
        else if (id <= 200) {
            quantize = id - 100;
            wave.snap = 1;
        } else if (id <= 202) {
            useDuration = id == 202;
            mode.setSelectedId(7, dontSendNotification);
        } else if (id < 600)
            threshold = (id - 300) * .001f;
        else if (id < 1000)
            minimum = (id - 600) * .001;
        else
            maximum = (id - 1000) * .001;
        showDuration();
        storeUI();
    }
    void resetCuts() {
        if (!p.model.sample)
            return;
        wave.remember();
        p.model.cuts = {0, p.model.sample->size()};
        p.model.bank = wave.selected = 0;
        p.publish();
    }
    void autoChop() {
        if (!p.model.sample)
            return;
        auto before = wave.snapshot();
        if (!p.model.chop(options())) {
            p.status = "Check slice lengths or reduce count (8192 max)";
            return;
        }
        wave.remember(std::move(before));
        wave.selected = 0;
        p.publish();
        p.status = mode.getText() + "  /  " + String(int(p.model.cuts.size()) - 1) + " slices";
    }
    void storeUI() {
        auto tree = p.params.state;
        tree.setProperty("wavRate", rate, nullptr);
        tree.setProperty("wavBits", bits, nullptr);
        tree.setProperty("wavChannels", channels, nullptr);
        tree.setProperty("wavTail", tail, nullptr);
        tree.setProperty("wavNorm", normalise, nullptr);
        tree.setProperty("mode", mode.getSelectedId(), nullptr);
        tree.setProperty("division", division.getSelectedId(), nullptr);
        tree.setProperty("bars", bars.getValue(), nullptr);
        tree.setProperty("slices", slices.getValue(), nullptr);
        tree.setProperty("snap", wave.snap, nullptr);
        tree.setProperty("zero", wave.zero, nullptr);
        tree.setProperty("quantize", quantize, nullptr);
        tree.setProperty("useDuration", useDuration, nullptr);
        tree.setProperty("ms", milliseconds.getValue(), nullptr);
        tree.setProperty("meter", beats, nullptr);
        tree.setProperty("threshold", threshold, nullptr);
        tree.setProperty("min", minimum, nullptr);
        tree.setProperty("max", maximum, nullptr);
        tree.setProperty("width", getWidth(), nullptr);
        tree.setProperty("height", getHeight(), nullptr);
    }
    std::function<void()> restoreFrame;
    void recall() {
        version = p.restoredVersion;
        auto tree = p.params.state;
        rate = int(tree.getProperty("wavRate", 48000));
        if (rate != 44100 && rate != 96000)
            rate = 48000;
        bits = int(tree.getProperty("wavBits", 24));
        if (bits != 16 && bits != 32)
            bits = 24;
        channels = int(tree.getProperty("wavChannels", 2)) == 1 ? 1 : 2;
        tail = bool(tree.getProperty("wavTail", false));
        normalise = bool(tree.getProperty("wavNorm", false));
        mode.setSelectedId(tree.getProperty("mode", 8), dontSendNotification);
        division.setSelectedId(tree.getProperty("division", 2), dontSendNotification);
        bars.setValue(tree.getProperty("bars", 4), dontSendNotification);
        slices.setValue(tree.getProperty("slices", 4), dontSendNotification);
        wave.snap = jlimit(1, 4, int(tree.getProperty("snap", 1)));
        wave.zero = wave.snap == 4 || bool(tree.getProperty("zero", false));
        if (wave.snap == 4)
            wave.snap = 1;
        quantize = jlimit(0, 100, int(tree.getProperty("quantize", 0)));
        useDuration = bool(tree.getProperty("useDuration", false));
        milliseconds.setValue(tree.getProperty("ms", 250), dontSendNotification);
        showDuration();
        beats = jlimit(3, 4, int(tree.getProperty("meter", 4)));
        minimum = jlimit(.001, 1., double(tree.getProperty("min", .04)));
        maximum = jlimit(0., 8., double(tree.getProperty("max", 0)));
        threshold = float(tree.getProperty("threshold", .08));
        if (restoreFrame) {
            restoreFrame();
            return;
        }
        setSize(jlimit(1080, 2120, int(tree.getProperty("width", 1260))),
                jlimit(720, 1400, int(tree.getProperty("height", 850))));
    }
    Wave wave;
    void showLab(bool docked, bool centre = false) {
        if (!p.workspace)
            p.workspace = std::make_shared<LabWorkspace>(p);
        p.workspace->attach(*this);
        p.workspace->open(docked, centre);
    }
    OwnedArray<TextButton> buttons;
    OwnedArray<Slider> dials;
    OwnedArray<AudioProcessorValueTreeState::SliderAttachment> attachments;
    OwnedArray<AudioProcessorValueTreeState::ButtonAttachment> toggles;
    ComboBox mode, division;
    Slider sampleTempo, bars, slices;
    Sample *last = nullptr;
    int key = -1, rate = 48000, bits = 24, beats = 4;
    int channels = 2;
    bool normalise = false, tail = false;
    double minimum = .04, maximum = 0;
    float threshold = .08f;
    Rect keyboard, deck;
    TextButton listen{"PREVIEW"}, cancelExport{"CANCEL WAV"};
#include "Presets.h"
#include "TempoControls.h"
    Editor(Processor &proc) : Surface(proc), wave(proc) {
        setLookAndFeel(&skin);
        addAndMakeVisible(appearance);
        addAndMakeVisible(deskButton);
        desk.command = [this](int i) { action(i); };
        deskButton.onClick = [this] { desk.setVisible(true); desk.sync(); };
        addChildComponent(picker);
        appearance.onClick = [this] { picker.open(); };
        addAndMakeVisible(wave);
        addAndMakeVisible(tapButton);
        tapButton.onClick = [this] { tapAt(Time::getMillisecondCounterHiRes()); };
        wave.gridBeats = [this] { return options().divisionBeats(); };
        addAndMakeVisible(chopSetup);
        chopSetup.onClick = [this] { chopMenu(); };
        addAndMakeVisible(milliseconds);
        milliseconds.setSliderStyle(Slider::IncDecButtons);
        milliseconds.setTextBoxStyle(Slider::TextBoxLeft, false, 57, 24);
        milliseconds.setRange(1, 60000, 1);
        addAndMakeVisible(listen);
        listen.onClick = [this] {
            if (p.model.sample)
                p.send({-2, 1});
        };
        addAndMakeVisible(cancelExport);
        cancelExport.onClick = [this] {
            if (p.render >= 0)
                p.cancel = true;
        };
        cancelExport.setVisible(false);
        StringArray names = {"LOAD",     "AUTO CHOP",  "FIND BPM", "EDIT",        "FULL",
                             "SYNC",     "LOOP",       "TRIPLET",  "CLEAN",       "RANDOM",
                             "NOTE LAB", "EXPORT WAV", "PRESETS",  "SETTINGS",    "UNDO",
                             "REDO",     "BANK -",     "BANK +",   "REV",         "GATE",
                             "LATCH",    "STOP",       "CLEAR",    "BPM OPTIONS", "CANCEL"};
        for (auto name : names) {
            int i = buttons.size();
            auto *b = buttons.add(new TextButton(name));
            addAndMakeVisible(b);
            if (i == 0 || i == 1 || i == 10 || i == 11) {
                b->getProperties().set("accent", i < 2 ? 1 : 2);
                b->setColour(TextButton::textColourOffId, ink);
            }
            if ((i >= 4 && i <= 8) || (i >= 18 && i <= 20)) {
                b->setClickingTogglesState(true);
                toggles.add(new AudioProcessorValueTreeState::ButtonAttachment(
                    p.params, controls[i <= 8 ? i + 29 : i + 20].id, *b));
            } else
                b->onClick = [this, i] { action(i); };
        }
        for (int dial = 0; dial < 34; dial++) {
            const int i = dial == 33 ? delayMix : dial;
            auto *d = dials.add(new Slider);
            addAndMakeVisible(d);
            d->setName(controls[i].id);
            int section = 0;
            while (section < 6 && i >= starts[section + 1])
                ++section;
            d->getProperties().set("accent", i == delayMix ? 4 : section);
            d->setSliderStyle(i >= 28 && i <= 31 ? Slider::LinearVertical
                                                 : Slider::RotaryHorizontalVerticalDrag);
            d->setTextBoxStyle(Slider::TextBoxBelow, false, 65, 16);
            attachments.add(
                new AudioProcessorValueTreeState::SliderAttachment(p.params, controls[i].id, *d));
            d->textFromValueFunction = [i](double n) {
                if (i == 13)
                    return String(n < .5 ? "LP" : n < 1.5 ? "HP" : "BP");
                if (i == 10)
                    return n >= 1000 ? String(n / 1000, 1) + "k" : String(int(n));
                return String(n, (i == 15 || i == 16 || i == 6)   ? 0
                                 : (i == 24 || i == 32 || i == 3) ? 3
                                                                  : 2);
            };
            d->valueFromTextFunction = [i](String str) {
                if (i == 13) {
                    if (str.equalsIgnoreCase("HP"))
                        return 1.;
                    if (str.equalsIgnoreCase("BP"))
                        return 2.;
                }
                return str.getDoubleValue() * (str.endsWithIgnoreCase("k") ? 1000. : 1.);
            };
            d->updateText();
            d->setDoubleClickReturnValue(true, controls[i].init);
        }
        for (auto *s : {&sampleTempo, &bars, &slices}) {
            addAndMakeVisible(s);
            s->setSliderStyle(Slider::IncDecButtons);
            s->setTextBoxStyle(Slider::TextBoxLeft, false, 57, 24);
            s->setRange(1, 64, 1);
            s->setValue(4, dontSendNotification);
        }
        sampleTempo.setRange(15, 600, .1);
        sampleTempo.setValue(p.model.tempo, dontSendNotification);
        sampleTempo.onValueChange = [this] {
            p.model.tempo = sampleTempo.getValue();
            p.publish();
        };
        mode.addItemList({"Transient", "Beat", "Bar", "Grid", "Equal", "BPM", "Custom", "Smart"}, 1);
        mode.setSelectedId(8);
        division.addItemList({"1/2", "1/4", "1/8", "1/16", "1/32"}, 1);
        division.setSelectedId(2);
        addAndMakeVisible(mode);
        addAndMakeVisible(division);
        recall();
        mode.onChange = division.onChange = bars.onValueChange = slices.onValueChange =
            milliseconds.onValueChange = [this] {
                showDuration();
                storeUI();
            };
        addAndMakeVisible(desk);
        desk.sync();
        buttons[11]->addMouseListener(this, false);
        if (p.workspace)
            p.workspace->attach(*this);
        startTimerHz(25);
    }
    ~Editor() override {
        picker.dismiss();
        if (key >= 0)
            p.send({key, 0});
        stopTimer();
        if (p.workspace)
            p.workspace->release(*this);
        setLookAndFeel(nullptr);
    }
    void timerCallback() override {
        if (desk.isVisible()) desk.sync();
        if (version != p.restoredVersion)
            recall();
        auto s = p.model.sample;
        if (s.get() != last) {
            last = s.get();
            wave.undo.clear();
            wave.redo.clear();
            wave.selected = 0;
            wave.moving = -1;
            wave.clearRegion();
            taps = {};
            wave.zoom = 1;
            wave.scroll = 0;
            sampleTempo.setValue(p.model.tempo, dontSendNotification);
        }
        for (int id : {1, 2, 3, 9, 11, 22, 23})
            buttons[id]->setEnabled(s != nullptr);
        buttons[10]->setToggleState(p.workspace && p.workspace->isVisible(), dontSendNotification);
        buttons[14]->setEnabled(!wave.undo.empty());
        buttons[15]->setEnabled(!wave.redo.empty());
        buttons[16]->setEnabled(p.model.bank > 0);
        buttons[17]->setEnabled((p.model.bank + 1) * 21 < int(p.model.cuts.size()) - 1);
        buttons[24]->setEnabled(p.progress >= 0);
        buttons[2]->setEnabled(s && p.progress < 0);
        buttons[22]->setEnabled(s || p.progress >= 0 || p.missing.isNotEmpty());
        buttons[0]->setButtonText(p.missing.isEmpty() ? "LOAD" : "LOCATE");
        listen.setEnabled(s != nullptr);
        listen.setToggleState(p.previewing, dontSendNotification);
        cancelExport.setVisible(p.render >= 0);
        chopSetup.setVisible(p.render < 0);
        repaint();
    }
    bool isInterestedInFileDrag(const StringArray &files) override {
        return files.size() == 1 && supportedAudio(File(files[0]));
    }
    void filesDropped(const StringArray &files, int, int) override {
        if (isInterestedInFileDrag(files))
            open(File(files[0]));
        else
            p.status = "Drop one supported audio file";
    }
    void open(File f) { p.load(f, p.missing.isEmpty() ? ValueTree() : p.params.copyState()); }
    void fallbackMenu() {
        const int current = roundToInt(p.values()[42]);
        PopupMenu tempos;
        for (int low = 30; low <= 300; low += 20) {
            PopupMenu range;
            const int high = jmin(300, low + 19);
            for (int bpm = low; bpm <= high; ++bpm)
                range.addItem(bpm, String(bpm) + " BPM", true, bpm == current);
            tempos.addSubMenu(String(low) + " - " + String(high), range, true, Image{},
                              low <= current && current <= high);
        }
        tempos.showMenuAsync(PopupMenu::Options().withTargetComponent(this),
                             [safe = Component::SafePointer<Editor>(this)](int bpm) {
                                 if (safe && bpm >= 30 && bpm <= 300)
                                     safe->p.set(42, float(bpm));
                             });
    }
    void settings() {
        StringArray items = {"Snap / free",
                             "Snap / beat",
                             "Snap / attack",
                             "Snap / zero",
                             "Sensitivity / high",
                             "Sensitivity / medium",
                             "Sensitivity / low",
                             "Min 20ms",
                             "Min 100ms",
                             "Max 1s",
                             "Max unlimited",
                             "Mono",
                             "8 voices",
                             "16 voices",
                             "32 voices",
                             "Standalone tempo = sample BPM",
                             "3/4",
                             "4/4",
                             "Reset chops",
                             "44.1 kHz",
                             "48 kHz",
                             "96 kHz",
                             "16 bit",
                             "24 bit",
                             "32 bit float",
                             normalise ? "Disable normalization" : "Normalize export",
                             tail ? "Disable tail" : "Render 6s tail",
                             channels == 2 ? "Export mono" : "Export stereo",
                             "Collect sample into Documents",
                             "MIDI Learn / mappings",
                             "Note Lab / dock inside sampler",
                             "Note Lab / centre floating window",
                             "Color skins",
                             "Set fallback BPM"};
        menu(this, items, [this](int n) {
            if (n <= 4) {
                wave.snap = n == 4 ? 1 : n;
                wave.zero = n == 4;
                quantize = 0;
            } else if (n <= 7)
                threshold = n == 5 ? .025f : n == 6 ? .08f : .22f;
            else if (n <= 9)
                minimum = n == 8 ? .02 : .1;
            else if (n <= 11)
                maximum = n == 10 ? 1 : 0;
            else if (n <= 15)
                p.set(41, n == 12 ? 1.f : float(1 << (n - 10)));
            else if (n == 16)
                p.set(42, float(p.model.tempo));
            else if (n <= 18)
                beats = n == 17 ? 3 : 4;
            else if (n == 19)
                resetCuts();
            else if (n >= 20 && n <= 22)
                rate = n == 20 ? 44100 : n == 21 ? 48000 : 96000;
            else if (n >= 23 && n <= 25)
                bits = 16 + 8 * (n - 23);
            else if (n == 26)
                normalise = !normalise;
            else if (n == 27)
                tail = !tail;
            else if (n == 28)
                channels = 3 - channels;
            else if (n == 34) {
                fallbackMenu();
                return;
            } else if (n == 33) {
                picker.open();
                return;
            } else if (n == 31 || n == 32) {
                showLab(n == 31, n == 32);
            } else if (n == 30) {
                controllerMenu();
            } else if (n == 29 && p.model.sample) {
                p.collect();
            }
            storeUI();
        });
    }
    WaveExport snapshot(int modeId) const {
        const bool take = modeId == 5;
        const auto values = p.values();
        const int index = modeId == 2 || (take && values[33] < .5f) ? wave.selected : -2;
        return {p.model,
                values,
                {},
                index,
                rate,
                bits,
                channels,
                p.fx.load(),
                p.tempo.load(),
                normalise,
                tail && modeId != 4,
                modeId == 4,
                modeId == 3};
    }
    void exportAudio() {
        if (!p.model.sample || p.render >= 0 || draggingWave)
            return;
        StringArray modes = {"Full processed", "Selected slice processed", "All slices to new folder",
                             "Original audio"};
        if (p.variations.selected >= 0)
            modes.add("Current variation / Take " + String(p.variations.selected + 1));
        const int reveal = modes.size() + 1;
        if (p.lastWave != File() && (p.render == savedWave || p.render == savedBatch))
            modes.add("Show last export in Explorer");
        menu(this, modes, [this, reveal](int n) {
            if (n == reveal) {
                p.lastWave.revealToUser();
                return;
            }
            if (!p.model.sample || p.render >= 0)
                return;
            auto request = snapshot(n);
            auto name = request.song.sample->file.getFileNameWithoutExtension();
            if (n == 5)
                name += " Take " + String(p.variations.selected + 1);
            else if (n == 2)
                name += " Slice " + String(request.slice + 1);
            else if (n != 3)
                name += n == 4 ? " Original" : " Processed";
            auto initial = File::getSpecialLocation(File::userMusicDirectory).getChildFile(name + ".wav");
            auto format = String(rate) + " Hz / " + String(bits) + (bits == 32 ? " float" : " bit") +
                          (channels == 1 ? " / mono" : " / stereo") + (normalise ? " / normalized" : "") +
                          (request.tail ? " / 6s tail" : "");
            choose(
                this, (n == 3 ? "Name slice folder / " : "Export WAV / ") + format, "*.wav", true,
                [this, request](File f) mutable {
                    request.destination = f.withFileExtension("wav");
                    if (!request.valid()) {
                        p.render = badTarget;
                        return;
                    }
                    if (!request.batch && request.destination != f && request.destination.exists()) {
                        menu(this, {"Cancel", "Replace " + request.destination.getFileName()},
                             [this, request](int answer) {
                                 if (answer == 2)
                                     launchExport(p, request);
                             });
                    } else
                        launchExport(p, request);
                },
                initial);
        });
    }
    void action(int i) {
        auto &m = p.model;
        auto s = m.sample;
        if (i == 0)
            choose(this, "Load audio", "*.wav;*.wave;*.aif;*.aiff;*.ogg;*.flac;*.mp3", false,
                   [this](File f) { open(f); });
        if (i == 3) {
            wave.edit = !wave.edit;
            buttons[i]->setToggleState(wave.edit, dontSendNotification);
        }
        if (i == 10)
            showLab(bool(p.params.state.getProperty("labDocked", false)));
        if (i == 11)
            exportAudio();
        if (i == 12)
            presets();
        if (i == 13)
            settings();
        if (i == 21) {
            p.send({-1, 0});
            p.playing = false;
        }
        if (i == 22)
            p.clear();
        if (i == 24 && p.progress >= 0)
            p.cancelLoad();
        if (!s)
            return;
        wave.selected = jlimit(0, int(m.cuts.size()) - 2, wave.selected);
        if (i == 1)
            autoChop();
        if (i == 2) {
            if (wave.hasRegion())
                tempoAction(14);
            else
                p.findTempo();
        }
        if (i == 9)
            randomise();
        if (i == 14 || i == 15)
            wave.history(i == 14);
        if (i == 16 || i == 17) {
            m.bank = jlimit(0, (int(m.cuts.size()) - 2) / 21, m.bank + (i == 16 ? -1 : 1));
            wave.selected = m.bank * 21;
            p.publish();
        }
        if (i == 23)
            tempoMenu();
    }
    static constexpr int starts[] = {0, 5, 10, 15, 19, 24, 28, 33};
    void resized() override {
        desk.setBounds(getLocalBounds());
        deskButton.setBounds(360,24,121,32);
        appearance.setBounds(203, 24, 151, 32);
        picker.setBounds(getLocalBounds());
        if (p.workspace && p.workspace->host.getComponent() == this)
            p.workspace->fitEditor();
        if (version >= 0) {
            p.params.state.setProperty("width", getWidth(), nullptr);
            p.params.state.setProperty("height", getHeight(), nullptr);
        }
        auto r = getLocalBounds().reduced(22);
        r.removeFromTop(50);
        auto row = r.removeFromTop(35);
        int w = row.getWidth() / 14;
        for (int i = 0; i < 14; i++)
            buttons[i]->setBounds(row.removeFromLeft(w).reduced(2));
        auto info = r.removeFromTop(31);
        listen.setBounds(info.removeFromLeft(104).reduced(2));
        tapButton.setBounds(info.removeFromLeft(62).reduced(2));
        cancelExport.setBounds(info.removeFromRight(112).reduced(2));
        chopSetup.setBounds(cancelExport.getBounds());
        wave.setBounds(r.removeFromTop(getHeight() / 4));
        row = r.removeFromTop(36);
        w = row.getWidth() / 11;
        for (auto *s : {&sampleTempo, &bars, &slices})
            s->setBounds(row.removeFromLeft(jmax(105, w + 4)).reduced(2));
        milliseconds.setBounds(slices.getBounds());
        mode.setBounds(row.removeFromLeft(w).reduced(2));
        division.setBounds(row.removeFromLeft(70).reduced(2));
        for (int i : {14, 15, 16, 17, 23, 24})
            buttons[i]->setBounds(row.removeFromLeft(row.getWidth() / (i < 18    ? 20 - i
                                                                       : i == 23 ? 2
                                                                                 : 1))
                                      .reduced(2));
        r.removeFromTop(19);
        keyboard = r.removeFromBottom(getHeight() / 7);
        row = r.removeFromBottom(34);
        for (int i = 18; i <= 22; i++)
            buttons[i]->setBounds(row.removeFromLeft(72).reduced(2));
        deck = r.reduced(0, 4);
        int dx = deck.getWidth() / 7;
        for (int k = 0; k < 7; k++) {
            auto part = deck.withX(deck.getX() + k * dx).withWidth(dx).withTrimmedTop(26);
            int h = part.getHeight() / 2;
            const int count = starts[k + 1] - starts[k] + (k == 4 ? 1 : 0);
            for (int j = 0; j < count; ++j) {
                int i = k == 4 && j == 5 ? 33 : starts[k] + j;
                int cols = j < 3 ? 3 : count - 3;
                int width = dx / cols;
                dials[i]->setBounds(part.getX() + j % 3 * width, part.getY() + j / 3 * h + 15, width,
                                    h - 16);
            }
        }
    }
    Rect keyRect(int i) const {
        int n = mapping(i), w = keyboard.getWidth() / 21;
        if (n > 0)
            return {keyboard.getX() + (n - 1) * w, keyboard.getY(), w - 2, keyboard.getHeight()};
        return {keyboard.getX() + mapping(i - 1) * w - w / 3, keyboard.getY(), 2 * w / 3,
                keyboard.getHeight() * 3 / 5};
    }
    bool draggingWave = false;
    void mouseDrag(const MouseEvent &e) override {
        if (e.eventComponent == this && key >= 0 && keyboard.contains(e.getPosition()))
            mouseDown(e);
        if (e.eventComponent == buttons[11] && e.getDistanceFromDragStart() > 6 && !draggingWave &&
            p.render == savedWave && p.lastWave.existsAsFile()) {
            draggingWave = true;
            DragAndDropContainer::performExternalDragDropOfFiles({p.lastWave.getFullPathName()}, false,
                                                                 this);
        }
    }
    void mouseDown(const MouseEvent &e) override {
        draggingWave = false;
        if (e.eventComponent != this)
            return;
        for (int pass : {-1, 1})
            for (int i = 60; i < 96; i++)
                if (mapping(i) * pass > 0 && keyRect(i).contains(e.getPosition())) {
                    if (key == i)
                        return;
                    if (key >= 0)
                        p.send({key, 0});
                    key = i;
                    const auto r = keyRect(i);
                    const float depth = float(e.y - r.getY()) / float(r.getHeight());
                    p.send({i, jlimit(.2f, 1.f, .2f + depth)});
                    return;
                }
    }
    void mouseUp(const MouseEvent &) override {
        if (key >= 0)
            p.send({key, 0});
        key = -1;
    }
    void paint(Graphics &g) override {
        ColourGradient metal(muted.interpolatedWith(p.theme.current().primary, .45f), 0, 0, panel, 0,
                             float(getHeight()), false);
        metal.addColour(.07, Colour(0xff495668));
        metal.addColour(.92, Colour(0xff354152));
        g.setGradientFill(metal);
        g.fillAll();

        box(g, getLocalBounds().reduced(4), ink, 14);
        box(g, getLocalBounds().reduced(9), Colour(0xff191e29), 12);
        for (int x : {15, getWidth() - 15})
            for (int y : {15, getHeight() - 15}) {
                g.setColour(muted.withAlpha(.7f));
                g.fillEllipse(float(x - 3), float(y - 3), 6.f, 6.f);
                g.setColour(ink);
                g.drawLine(float(x - 2), float(y + 1), float(x + 2), float(y - 1), 1.5f);
            }
        for (int y : {27, 41}) {
            g.setColour(p.theme.current().primary);
            g.drawRoundedRectangle(33.f, float(y), 25.f, 11.f, 2.f, 2.f);
        }
        label(g, {63, 16, 134, 48}, "DS BOY", paper, 32);
        label(g, {486, 20, getWidth() - 831, 40}, p.loadingMessage(), p.theme.current().secondary, 15);
        label(g, {getWidth() - 340, 20, 180, 40},
              String(p.hasHostTempo ? "DAW BPM   " : "FALLBACK   ") + String(p.tempo.load(), 1), paper, 17);
        for (int c = 0; c < 2; c++) {
            float v = p.meter[c];
            label(g, {getWidth() - 164, 26 + c * 13, 14, 13}, c ? "R" : "L", muted, 11);
            for (int seg = 0; seg < 24; seg++) {
                float db = Decibels::gainToDecibels(v);
                auto colour = seg == 23   ? Colours::red
                              : seg >= 20 ? Colours::orange
                                          : p.theme.current().primary;
                box(g, {getWidth() - 146 + seg * 5, 29 + c * 13, 4, 8},
                    (db >= -46 + 2 * seg || (seg == 23 && p.clipped[c].load())) ? colour : ink, 1);
            }
        }
        auto s = p.model.sample;
        if (s)
            label(g, {195, 109, getWidth() - 337, 26},
                  s->file.getFileName() + "    /    " + String(s->duration(), 2) + " s    /    " +
                      String(int(s->rate)) + " Hz    /    " + String(s->data.getNumChannels()) +
                      " ch    /    " + String(int(p.model.cuts.size()) - 1) + " slices    /    " +
                      String((s->duration() - p.model.offset) * p.model.tempo / (60 * beats), 2) +
                      " bars   " + String(beats) + "/4",
                  paper);
        else
            label(g, {195, 109, getWidth() - 337, 26}, "SAMPLER READY", muted, 12);
        int j = 0;
        for (auto *d : {&sampleTempo, &bars, &slices})
            label(g, d->getBounds().translated(0, 25).withHeight(20),
                  j++ == 0                    ? "SAMPLE BPM"
                  : d == &bars                ? "BARS"
                  : mode.getSelectedId() == 7 ? (useDuration ? "SLICE MS" : "SLICES")
                                              : "SLICES/BAR",
                  muted, 11);
        label(g, {mode.getX(), mode.getBottom(), getWidth() - mode.getX() - 24, 18},
              wave.edit
                  ? "SHIFT + CLICK  add    /    DRAG  move    /    RIGHT CLICK  remove    /    WHEEL "
                    " zoom    /    SHIFT + WHEEL  scroll"
                  : "WHEEL   zoom      /      SHIFT + WHEEL   scroll      /      ALT + DRAG   BPM range",
              muted, 11);
        const char *titles[] = {"TEXTURE", "PLAY", "FILTER", "CRUSHER", "DELAY", "AMP ENV", "OUTPUT"};
        for (int k = 0; k < 7; k++) {
            int w = deck.getWidth() / 7;
            auto r = deck.withX(deck.getX() + k * w).withWidth(w).reduced(2);
            box(g, r, ink, 7);
            box(g, r.reduced(1), panel, 6);
            auto accent = p.theme.current().accent(k);
            box(g, {r.getX() + 10, r.getY() + 11, 5, 5}, accent, 2);
            g.setColour(ink);
            g.drawHorizontalLine(r.getY() + 24, float(r.getX() + 4), float(r.getRight() - 4));
            label(g, r.removeFromTop(25), titles[k], p.theme.current().accent(k), 14);
        }
        for (int i = 0; i < dials.size(); i++)
            label(g, dials[i]->getBounds().translated(0, -15).withHeight(15), dials[i]->getName(), paper,
                  11);
        bool full = p.raw[33]->load() > .5f;
        String feedback =
            full ? "FULL   /   CHROMATIC    C5 = 60" : "C5  /  MIDI 60     /     BLACK KEYS   FX";
        if (s && !full)
            feedback = "SLICE " + String(wave.selected + 1) + "    /    " + String(wave.zoom, 1) +
                       "x    /    C5 = 60";
        if (p.fx != 0) {
            feedback = "FX ";
            for (int i = 0; i < 15; i++)
                if (p.fx & (1 << i))
                    feedback += "   " + String(effects[i]);
        }
        label(g, {392, keyboard.getY() - 34, getWidth() - 425, 34},
              "BANK " + String(p.model.bank + 1) + "    /    " +
                  (p.render >= 0               ? "Rendering " + String(p.render.load()) + "%"
                   : p.render == savedWave     ? "Saved / " + p.lastWave.getFileName()
                   : p.render == savedBatch    ? "Slices saved / " + p.lastWave.getFileName()
                   : p.render == cancelledWave ? String("WAV export cancelled")
                   : p.render == failedWave    ? String("WAV failed / check disk space and permissions")
                   : p.render == badTarget     ? String("Choose a new WAV name and valid slice")
                                               : feedback),
              p.theme.current().primary);
        for (int pass : {1, -1})
            for (int i = 60; i < 96; i++) {
                int n = mapping(i);
                if (n * pass < 0)
                    continue;
                auto r = keyRect(i);
                bool on = (full || n > 0) ? (p.keys.load() & (1ULL << (i - 60))) != 0
                                          : (p.fx & (1 << (-n - 1))) != 0;
                bool mapped = full || n < 0 || n + p.model.bank * 21 < int(p.model.cuts.size());
                Colour face = on ? p.theme.current().primary : n < 0 ? ink : mapped ? paper : muted;
                box(g, r, face.darker(.45f), 4);
                box(g, r.withTrimmedBottom(4), face, 4);
                if (n < 0) {
                    box(g, {r.getX() + 4, r.getY() + 5, r.getWidth() - 8, 3},
                        on ? ink : p.theme.current().accent(i), 1);
                }
                String caption = full     ? MidiMessage::getMidiNoteName(i, true, true, 5)
                                 : n < 0  ? String(effects[-n - 1])
                                 : mapped ? String(n + p.model.bank * 21) + " / " + String(i)
                                          : String("-");
                label(g, r.removeFromBottom(25), caption, on || n > 0 ? ink : paper, 11);
            }
    }
};
// Transform only the content. Windows and the host retain ownership of editor DPI.
struct SamplerFrame final : AudioProcessorEditor {
    Editor panel;
    explicit SamplerFrame(Processor &proc) : AudioProcessorEditor(proc), panel(proc) {
        addAndMakeVisible(panel);
        panel.restoreFrame = [this] { restoreSize(); };
        restoreSize();
        setResizable(true, true);
        setResizeLimits(756, 510, 2120, 1400);
    }
    void restoreSize() {
        auto tree = panel.p.params.state;
        setSize(jlimit(756, 2120, int(tree.getProperty("frameWidth", 945))),
                jlimit(510, 1400, int(tree.getProperty("frameHeight", 638))));
    }
    void resized() override {
        if (getWidth() <= 0 || getHeight() <= 0)
            return;
        const float scale = jmin(1.f, getWidth() / 1260.f, getHeight() / 850.f);
        panel.setTransform(AffineTransform::scale(scale));
        panel.setSize(int(getWidth() / scale + .001f), int(getHeight() / scale + .001f));
        auto tree = panel.p.params.state;
        tree.setProperty("frameWidth", getWidth(), nullptr);
        tree.setProperty("frameHeight", getHeight(), nullptr);
    }
};
AudioProcessorEditor *Processor::createEditor() { return new SamplerFrame(*this); }
