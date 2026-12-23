struct Lab : Component, Surface, private Timer {
    std::vector<std::vector<Note>> undo, redo;
    std::vector<Note> clipboard;
    std::vector<int> selected;
    double zoom = 1, left = 0, gain = 1;
    int base = 36, rows = 48, drag = -1;
    bool resize = false;
    int downX = 0, downKey = 0;
    double cue = -1;
    double minConfidence = .55;
    TextButton threshold;
    void showConfidence() {
        threshold.setButtonText("GRAB  " + String(roundToInt(minConfidence * 100)) + "%");
    }
#include "LabTools.h"
    Sample *last = nullptr;
    std::weak_ptr<Sample> lastSource;
    void active(bool show) {
        if (show) {
            timerCallback();
            startTimerHz(24);
        } else {
            stopTimer();
            if (drag >= 0 && lastSource.lock() == p.model.sample && p.model.sample)
                p.publish();
            drag = -1;
        }
    }
    int version = -1;
    void recall() {
        version = p.restoredVersion;
        auto t = p.params.state;
        minConfidence = jlimit(0., 1., double(t.getProperty("grabConfidence", .55)));
        showConfidence();
        gain = jlimit(.25, 4., double(t.getProperty("labGain", 1)));
        zoom = jlimit(1., 128., double(t.getProperty("labZoom", 1)));
        rows = jlimit(24, 96, int(t.getProperty("labRows", 48)));
        base = jlimit(24, 120 - rows, int(t.getProperty("labBase", 36)));
        left = jlimit(0., 1 - 1 / zoom, double(t.getProperty("labLeft", 0)));
        p.sound = int(t.getProperty("labSound", 1));
        p.labLoop = bool(t.getProperty("labLoop", false));
        buttons[2]->setToggleState(p.labLoop, dontSendNotification);
    }
    void save() {
        auto t = p.params.state;
        t.setProperty("grabConfidence", minConfidence, nullptr);
        t.setProperty("labGain", gain, nullptr);
        t.setProperty("labZoom", zoom, nullptr);
        t.setProperty("labRows", rows, nullptr);
        t.setProperty("labBase", base, nullptr);
        t.setProperty("labLeft", left, nullptr);
        t.setProperty("labSound", p.sound.load(), nullptr);
        t.setProperty("labLoop", p.labLoop.load(), nullptr);
    }
    Skin skin{p.theme, *this};
    Image display;
    double renderedGain = 0;
    int renderedTheme = -1;
    OwnedArray<TextButton> buttons;
    ~Lab() override { setLookAndFeel(nullptr); }
    Lab(Processor &proc) : Surface(proc) {
        setLookAndFeel(&skin);
        StringArray names = {"PLAY",   "STOP",     "LOOP",   "QUICK GRAB", "PIANO",  "SYNTH",
                             "MUTE",   "QUANTIZE", "CREATE", "UNDO",       "REDO",   "MIDI",
                             "COPY",   "PASTE",    "DELETE", "GAIN +",     "GAIN -", "ZOOM +",
                             "ZOOM -", "OCT +",    "OCT -",  "RANGE"};
        for (auto name : names) {
            int i = buttons.size();
            auto *b = buttons.add(new TextButton(name));
            addAndMakeVisible(b);
            b->onClick = [this, i] {
                timerCallback();
                action(i);
                save();
            };
        }
        addAndMakeVisible(threshold);
        threshold.onClick = [this] {
            menu(this, {"Include all estimates", "Minimum 55%", "Minimum 70%", "Minimum 85%"},
                 [this](int id) {
                     minConfidence = id == 1 ? 0. : id == 2 ? .55 : id == 3 ? .70 : .85;
                     showConfidence();
                     save();
                 });
        };
        for (int index : {0, 3, 8, 11}) {
            buttons[index]->getProperties().set("accent", index == 0 || index == 3 ? 1 : 2);
            buttons[index]->setColour(TextButton::textColourOffId, ink);
        }
        buttons[11]->addMouseListener(this, false);
        recall();
        startTimerHz(24);
        setSize(1050, 660);
    }
    void timerCallback() override {
        if (version != p.restoredVersion)
            recall();
        if (last != p.model.sample.get() || lastSource.lock() != p.model.sample) {
            lastSource = p.model.sample;
            last = p.model.sample.get();
            display = {};
            cue = -1;
            undo.clear();
            redo.clear();
            selected.clear();
            drag = -1;
        }
        buttons[0]->setToggleState(p.playing.load(), dontSendNotification);
        buttons[9]->setEnabled(!undo.empty());
        buttons[10]->setEnabled(!redo.empty());
        for (int i = 4; i <= 6; ++i)
            buttons[i]->setToggleState(p.sound == (i == 6 ? 0 : i - 3), dontSendNotification);
        repaint();
    }
    void resized() override {
        threshold.setBounds(6, getHeight() - 25, 100, 23);
        int i = 0;
        for (auto *b : buttons) {
            int w = (getWidth() - 20) / 11;
            b->setBounds(10 + i % 11 * w, 10 + 30 * (i / 11), w - 3, 27);
            i++;
        }
    }
    void remember() {
        p.playing = false;
        if (undo.size() >= 64)
            undo.erase(undo.begin());
        undo.push_back(p.model.notes);
        redo.clear();
    }
    void action(int id) {
        auto &m = p.model;
        auto &n = m.notes;
        if (!m.sample)
            return;
        switch (id) {
        case 0: {
            p.preview.clear();
            double start = m.sample->duration();
            for (int i : selected) {
                p.preview.push_back(n[i]);
                start = jmin(start, n[i].start);
            }
            p.publish(true);
            p.labTime = selected.empty() ? (cue >= 0 ? cue : left * m.sample->duration()) : start;
            p.playing = true;
            return;
        }
        case 1:
            p.playing = false;
            p.preview.clear();
            p.labTime = 0;
            cue = -1;
            return;
        case 2:
            p.labLoop = !p.labLoop;
            buttons[id]->setToggleState(p.labLoop, dontSendNotification);
            return;
        case 3:
            remember();
            n.clear();
            for (auto note : m.sample->notes)
                if (note.confidence >= minConfidence)
                    n.push_back(note);
            selected.clear();
            break;
        case 4:
        case 5:
        case 6:
            p.sound = id == 6 ? 0 : id - 3;
            return;
        case 7:
            remember();
            for (int i = 0; i < int(n.size()); ++i) {
                if (!selected.empty() && !chosen(i))
                    continue;
                auto &a = n[i];
                double tick = 15 / m.tempo * (p.raw[36]->load() > .5 ? 2. / 3 : 1.);
                a.start = jmax(0., m.offset + round((a.start - m.offset) / tick) * tick);
                bounded(a);
            }
            break;
        case 8:
            menu(this,
                 {"Major triad", "Minor triad", "Major seventh", "I - V - vi - IV",
                  "Minor pentatonic melody", "Bass / roots and octaves"},
                 [this, source = m.sample](int kind) {
                     if (source == p.model.sample)
                         generate(kind);
                 });
            return;
        case 9:
        case 10: {
            auto &a = id == 9 ? undo : redo;
            auto &b = id == 9 ? redo : undo;
            if (a.empty())
                return;
            b.push_back(n);
            n = a.back();
            a.pop_back();
            selected.clear();
            break;
        }
        case 11:
            midiMenu();
            return;
        case 12:
            clipboard.clear();
            for (int i : selected)
                clipboard.push_back(n[i]);
            return;
        case 13:
            if (clipboard.empty())
                return;
            remember();
            selected.clear();
            for (auto a : clipboard) {
                a.start += 60 / m.tempo;
                if (a.start >= m.sample->duration())
                    continue;
                bounded(a);
                selected.push_back(int(n.size()));
                n.push_back(a);
            }
            break;
        case 14:
            remember();
            std::sort(selected.rbegin(), selected.rend());
            for (int i : selected)
                n.erase(n.begin() + i);
            selected.clear();
            break;
        case 15:
            gain = jmin(4., gain + .25);
            return;
        case 16:
            gain = jmax(.25, gain - .25);
            return;
        case 17:
        case 18:
            zoom = jlimit(1., 128., zoom * (id == 17 ? 2 : .5));
            left = jmin(left, 1 - 1 / zoom);
            return;
        case 19:
        case 20:
            base = jlimit(24, 120 - rows, base + (id == 19 ? 12 : -12));
            return;
        case 21:
            rows = rows == 48 ? 24 : rows == 24 ? 96 : 48;
            base = jmin(base, 120 - rows);
            return;
        }
        p.playing = false;
        p.publish();
    }
    int top() const { return 94; }
    int h() const { return (getHeight() - 120) / 2; }
    int x(double t) const {
        return 60 + int((t / p.model.sample->duration() - left) * zoom * (getWidth() - 60));
    }
    double time(int pos) const {
        return (left + (pos - 60.) / (getWidth() - 60) / zoom) * p.model.sample->duration();
    }
    int y(int key) const { return top() + (base + rows - 1 - key) * h() / rows; }
    int pitch(int pos) const { return base + rows - 1 - (pos - top()) % h() * rows / h(); }
    Rect rect(Note n) const {
        return {x(n.start), y(n.key) + h(), jmax(4, x(n.start + n.length) - x(n.start)),
                jmax(3, h() / rows)};
    }
    void paint(Graphics &g) override {
        g.fillAll(ink);
        auto s = p.model.sample;
        if (!s) {
            label(g, getLocalBounds(), "Load audio in DS BOY");
            return;
        }
        int w = getWidth();
        g.setImageResamplingQuality(Graphics::lowResamplingQuality);
        if (!display.isValid() || renderedGain != gain || renderedTheme != p.theme.active) {
            display = s->spectrum.createCopy();
            renderedGain = gain;
            renderedTheme = p.theme.active;
            if (display.isValid()) {
                std::array<Colour, 256> lut;
                for (int i = 0; i < 256; ++i)
                    lut[i] = p.theme.current().heat(jmin(1.f, float(i * gain / 255.)));
                Image::BitmapData pixels(display, Image::BitmapData::readWrite);
                for (int row = 0; row < pixels.height; ++row)
                    for (int col = 0; col < pixels.width; ++col) {
                        auto value = pixels.getPixelColour(col, row);
                        pixels.setPixelColour(col, row,
                                              lut[size_t(roundToInt(255 * value.getBrightness()))]);
                    }
            }
        }
        auto &img = display;
        g.drawImage(img, 60, top(), w - 60, h(), int(left * img.getWidth()), 120 - base - rows,
                    jmax(1, int(img.getWidth() / zoom)), rows);
        for (int k = base + rows - 1; k >= base; --k) {
            bool black = MidiMessage::isMidiNoteBlack(k);
            int row = y(k) + h();
            box(g, {0, row, 59, h() / rows}, black ? panel : paper, 0);
            if (k % 12 == 0) {
                box(g, {1, row - 7, 40, 13}, p.theme.current().primary, 1);
                label(g, {0, row - 7, 40, 13}, MidiMessage::getMidiNoteName(k, true, true, 5), ink, 11);
                label(g, {0, y(k) - 6, 58, 12}, String(int(MidiMessage::getMidiNoteInHertz(k))) + " Hz",
                      p.theme.current().primary, 11);
            }
            g.setColour(black ? panel : Colour(0xff303747));
            g.fillRect(60, row, w - 60, h() / rows - 1);
        }
        Graphics::ScopedSaveState save(g);
        g.reduceClipRegion(60, 70, w - 60, getHeight() - 70);
        double step = 60 / p.model.tempo;
        const int beats = jlimit(3, 4, int(p.params.state.getProperty("meter", 4)));
        const int division = p.raw[36]->load() > .5f ? 6 : 4;
        const double now = p.playing ? p.labTime.load()
                                     : (p.previewing || p.soundingKey >= 0 ? p.head.load() * s->duration()
                                                                           : p.labTime.load());
        for (double t = p.model.offset; t < s->duration(); t += step) {
            int col = x(t);
            if (col < 60)
                continue;
            if (col > w)
                break;
            if (x(t + step) - col > division * 7) {
                g.setColour(muted.withAlpha(.14f));
                for (int sub = 1; sub < division; ++sub)
                    g.drawVerticalLine(x(t + step * sub / division), float(top() + h()),
                                       float(top() + 2 * h()));
            }
            g.setColour(int(round((t - p.model.offset) / step)) % beats == 0
                            ? p.theme.current().primary.withAlpha(.55f)
                            : muted.withAlpha(.4f));
            g.drawVerticalLine(col, 94.f, float(top() + 2 * h()));
            if (x(t + step) - col > 40 || int(round((t - p.model.offset) / step)) % 8 == 0)
                label(g, {col, 72, 48, 20}, String(t, 2), muted, 11);
        }
        int i = 0;
        for (auto n : p.model.notes) {
            if (n.key >= base && n.key < base + rows)
                box(g, rect(n),
                    p.playing && now >= n.start && now < n.start + n.length ? p.theme.current().secondary
                    : chosen(i)                                             ? p.theme.current().highlight
                    : n.confidence < .8
                        ? Colours::orange
                        : p.theme.current().primary.withAlpha(.3f + .7f * n.velocity / 127.f),
                    2);
            ++i;
        }
        g.setColour(p.theme.current().secondary);
        g.drawVerticalLine(x(now), 94.f, float(top() + 2 * h()));
        String detail =
            String(int(p.model.notes.size())) + " NOTES    /    " + String(p.model.tempo, 1) + " BPM";
        if (p.raw[34]->load() > .5f)
            detail += "   >   " + String(p.tempo.load(), 1) + " BPM";
        if (!selected.empty() && selected.front() < int(p.model.notes.size())) {
            const auto &n = p.model.notes[selected.front()];
            detail += "    /    " + String(int(selected.size())) + " SELECTED    /    " +
                      MidiMessage::getMidiNoteName(n.key, true, true, 5) + "    " + String(n.start, 3) +
                      " s    +" + String(n.length, 3) + " s    VEL " + String(n.velocity) + "    " +
                      String(roundToInt(n.confidence * 100)) + "%";
        } else
            detail += "    /    Shift + click to select    /    Shift + wheel velocity    /    Orange = "
                      "uncertain";
        label(g, {112, getHeight() - 25, w - 120, 24}, detail, muted, 12);
    }
    void mouseWheelMove(const MouseEvent &e, const MouseWheelDetails &d) override {
        timerCallback();
        if (e.mods.isShiftDown()) {
            remember();
            for (int i : selected) {
                auto &v = p.model.notes[i].velocity;
                v = jlimit(1, 127, v + (d.deltaY > 0 ? 5 : -5));
            }
            p.publish();
        } else
            left = jlimit(0., 1 - 1 / zoom, left - d.deltaY * .3 / zoom);
        save();
    }
    void mouseDown(const MouseEvent &e) override {
        timerCallback();
        if (e.eventComponent != this)
            return;
        if (p.model.sample && e.x >= 60 && e.y >= 70 && e.y < top()) {
            p.playing = false;
            cue = time(e.x);
            p.labTime = cue;
            selected.clear();
            left = jlimit(0., 1 - 1 / zoom, left);
            return;
        }
        if (!p.model.sample || e.y < top() || e.y >= top() + 2 * h())
            return;
        downX = e.x;
        int k = downKey = pitch(e.y);
        p.audition = k;
        if (e.x < 60)
            return;
        auto &notes = p.model.notes;

        for (int i = int(notes.size()) - 1; i >= 0; i--)
            if (e.y >= top() + h() && rect(notes[i]).contains(e.getPosition())) {
                if (!chosen(i)) {
                    if (!e.mods.isShiftDown())
                        selected.clear();
                    selected.push_back(i);
                } else if (e.mods.isShiftDown()) {
                    selected.erase(std::find(selected.begin(), selected.end(), i));
                    return;
                }
                if (e.mods.isRightButtonDown()) {
                    action(14);
                    return;
                }
                remember();
                drag = i;
                resize = e.x >= rect(notes[i]).getRight() - 5;
                return;
            }
        if (!e.mods.isShiftDown())
            selected.clear();
        if (e.mods.isRightButtonDown())
            return;
        remember();
        drag = int(notes.size());
        selected.push_back(drag);
        notes.push_back({k, time(e.x), 30 / p.model.tempo});
        bounded(notes.back());
        resize = true;
        p.publish();
    }
    void mouseDrag(const MouseEvent &e) override {
        if (e.eventComponent == buttons[11] && e.getDistanceFromDragStart() > 6 &&
            p.lastMidi.existsAsFile()) {
            DragAndDropContainer::performExternalDragDropOfFiles({p.lastMidi.getFullPathName()}, false,
                                                                 this);
            return;
        }
        if (last == p.model.sample.get())
            dragGroup(e.x, e.y);
    }
    void mouseUp(const MouseEvent &) override {
        if (drag >= 0)
            p.publish();
        drag = -1;
    }
};
