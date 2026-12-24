struct WaveDesk final : Component, Surface {
    Wave view;
    OwnedArray<TextButton> tools;
    std::function<void(int)> command;
    std::weak_ptr<Sample> last;
    int cursor = 0, anchor = 0, recordMode = 1, duration = 30;
    bool looping = false, append = false, scrolling = false;
    Rect track;
    std::vector<float> livePeaks;
    int peakFrames = 0;
    void paintRecording(Graphics &g, Rect area) {
        auto &s = *p.recording.audio;
        const int frames = p.recording.frames.load();
        if (peakFrames > frames || int(livePeaks.size()) != area.getWidth()) {
            peakFrames = 0;
            livePeaks.assign(area.getWidth(), 0.f);
        }
        // Read only the immutable prefix published by the audio thread.
        int stride = (s.size() + area.getWidth() - 1) / area.getWidth();
        while (peakFrames < frames) {
            int col = peakFrames / stride;
            int count = jmin(frames - peakFrames, stride - peakFrames % stride);
            float peak = 0;
            for (int ch = 0; ch < 2; ++ch) {
                auto *samples = s.data.getReadPointer(ch, peakFrames);
                for (int i = 0; i < count; ++i)
                    peak = jmax(peak, std::abs(samples[i]));
            }
            livePeaks[col] = jmax(livePeaks[col], peak);
            peakFrames += count;
        }
        if (!frames) {
            label(g, area, "ARMED   /   Waiting for input or transport", Colours::salmon, 24);
            return;
        }
        g.setColour(Colours::salmon);
        for (int i = 0; i <= jmin(area.getWidth() - 1, frames / stride); ++i) {
            float h = jmin(1.f, livePeaks[i]) * area.getHeight() * .45f;
            g.drawVerticalLine(area.getX() + i, area.getCentreY() - h, area.getCentreY() + h + 1);
        }
    }
    explicit WaveDesk(Processor &proc) : Surface(proc), view(proc) {
        setWantsKeyboardFocus(true);
        setOpaque(true);
        StringArray names{"LOOP",     "PLAY",   "STOP",    "OPEN",     "SAVE AS", "UNDO",   "REDO",
                          "SAMPLER",  "CUT",    "COPY",    "PASTE",    "DELETE",  "CROP",   "SILENCE",
                          "REVERSE",  "NORM",   "FADE IN", "FADE OUT", "DC FIX",  "+3 dB",  "-3 dB",
                          "ALL",      "MARK",   "CHOP",    "FIT",      "ZOOM -",  "ZOOM +", "FIND BPM",
                          "NOTE LAB", "EXPORT", "CANCEL"};
        if (p.mixer)
            names.addArray(StringArray{"REC", "ON INPUT", "30 s", "APPEND"});
        for (auto name : names) {
            int i = tools.size();
            auto *button = tools.add(new TextButton(name));
            addAndMakeVisible(button);
            if (i == 15)
                button->setTooltip("Normalize peak to 99%");
            if (i == 18)
                button->setTooltip("Remove DC offset");
            if (i == 21)
                button->setTooltip("Select all audio");
            if (i < 3 || i == 31) {
                button->getProperties().set("transport", i + 1);
                button->setTooltip(name);
            }
            button->onClick = [this, i] { run(i); };
        }
    }
    void sync() {
        if (last.lock() != p.model.sample) {
            last = p.model.sample;
            view.clearRegion();
            view.zoom = 1;
            view.scroll = 0;
            cursor = view.selected = 0;
        }
        auto ready = p.model.sample != nullptr && p.progress < 0 && !p.recording.audio;
        for (int i = 0; i < tools.size(); ++i) {
            bool enabled = ready;
            if (i == 0 || i == 2 || ((i == 7 || i == 28) && !p.recording.audio))
                enabled = true;
            if (i == 3 || i >= 31)
                enabled = !p.recording.audio && p.progress < 0;
            if (i == 5 || i == 6)
                enabled = !(i == 5 ? p.past : p.future).empty() && p.progress < 0 && !p.recording.audio;
            if (i == 10)
                enabled = ready && p.clipboard.audio != nullptr;
            if (i == 30)
                enabled = p.progress >= 0;
            tools[i]->setEnabled(enabled);
            tools[i]->setToggleState((i == 0 && looping) || (i == 1 && p.previewing) ||
                                         (i == 31 && p.armed) || (i == 34 && append),
                                     dontSendNotification);
        }
        repaint();
    }
    void zoomAt(double factor, double focus) {
        double before = view.scroll + focus / view.zoom;
        view.zoom = jlimit(1., 1024., view.zoom * factor);
        view.scroll = jlimit(0., 1. - 1. / view.zoom, before - focus / view.zoom);
        repaint();
    }
    void run(int i) {
        sync();
        if (!tools[i]->isEnabled())
            return;
        auto s = p.model.sample;
        int a = view.hasRegion() ? view.regionFirst : 0;
        int b = view.hasRegion() ? view.regionEnd : s ? s->size() : 0;
        auto play = [&] { p.send({-3, looping ? 1.f : 0.f, view.hasRegion() ? a : cursor, b}); };
        switch (i) {
        case 0:
            looping = !looping;
            if (p.previewing)
                play();
            break;
        case 1:
            play();
            break;
        case 2:
            p.armed = false;
            command(21);
            break;
        case 3:
            command(0);
            break;
        case 4:
            choose(
                this, "Save selection as WAV", "*.wav", true,
                [this, s, a, b](File f) {
                    if (!f.hasFileExtension("wav") && f.withFileExtension("wav").existsAsFile()) {
                        p.status = "WAV already exists / choose a new filename";
                        return;
                    }
                    if (p.model.sample == s)
                        p.editAudio(Processor::saveRange, a, b, {}, f.withFileExtension("wav"));
                },
                File::getSpecialLocation(File::userDocumentsDirectory).getChildFile("Selection.wav"));
            break;
        case 5:
        case 6:
            p.historyStep(i == 5);
            break;
        case 7:
            setVisible(false);
            break;
        case 8:
        case 9:
            p.clipboard = {s, a, b};
            p.status = "Copied selection";
            if (i == 8 && b - a < s->size())
                p.editAudio(Processor::cut, a, b, {});
            break;
        case 10:
            if (!view.hasRegion())
                a = b = cursor;
            p.editAudio(Processor::paste, a, b, p.clipboard);
            break;
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 16:
        case 17:
        case 18:
        case 19:
        case 20: {
            constexpr Processor::Edit ops[]{
                Processor::cut,          Processor::crop,           Processor::silenceRange,
                Processor::reverseRange, Processor::normalizeRange, Processor::fadeIn,
                Processor::fadeOut,      Processor::removeDC,       Processor::amplify,
                Processor::attenuate};
            p.editAudio(ops[i - 11], a, b, {});
            break;
        }
        case 21:
            view.regionFirst = 0;
            view.regionEnd = s->size();
            break;
        case 22:
            view.insertAt(view.hasRegion() ? a : cursor);
            break;
        case 23:
            command(1);
            break;
        case 24:
            view.zoom = 1;
            view.scroll = 0;
            break;
        case 25:
        case 26:
            zoomAt(i == 25 ? .5 : 2., .5);
            break;
        case 27:
            p.findTempo(a, b);
            break;
        case 28:
            command(10);
            break;
        case 29:
            command(11);
            break;
        case 30:
            p.cancelLoad();
            break;
        case 31:
            livePeaks.clear();
            p.arm(recordMode, append, duration);
            break;
        case 32:
            recordMode = (recordMode + 1) % 3;
            tools[i]->setButtonText(recordMode == 0 ? "NOW" : recordMode == 1 ? "ON INPUT" : "ON PLAY");
            break;
        case 33:
            duration = duration == 30 ? 60 : duration == 60 ? 10 : 30;
            tools[i]->setButtonText(String(duration) + " s");
            break;
        case 34:
            append = !append;
            break;
        }
        sync();
    }
    bool keyPressed(const KeyPress &k) override {
        if (k == KeyPress::spaceKey)
            run(p.previewing || p.armed ? 2 : 1);
        else if (k == KeyPress::deleteKey)
            run(11);
        else if (k.getModifiers().isCommandDown()) {
            int id = String("OCXVAYZ").indexOfChar(juce_wchar(k.getKeyCode()));
            if (id < 0)
                return false;
            constexpr int ids[]{3, 9, 8, 10, 21, 6, 5};
            run(ids[id]);
        } else
            return false;
        return true;
    }
    void resized() override {
        int w = getWidth(), h = getHeight();
        auto row = [&](int first, int n, Rect area) {
            for (int i = 0; i < n; i++)
                tools[first + i]->setBounds(area.removeFromLeft(area.getWidth() / (n - i)).reduced(2));
        };
        row(0, 3, {16, 17, 242, 54});
        row(3, 4, {16, 94, 370, 47});
        row(7, 1, {w - 161, 10, 145, 39});
        if (p.mixer)
            row(31, 4, {260, 17, 360, 54});
        row(8, 8, {w / 2, 54, w / 2 - 16, 49});
        row(16, 8, {w / 2, 103, w / 2 - 16, 49});
        row(24, 3, {12, h - 46, 228, 40});
        row(27, 4, {w - 416, h - 46, 404, 40});
        view.setBounds(10, 196, w - 20, h - 284);
        track = {10, h - 84, w - 20, 32};
    }
    void paint(Graphics &g) override {
        int w = getWidth(), h = getHeight();
        auto accent = p.theme.current().primary;
        g.fillAll(Colour(0xff20252e));
        g.setGradientFill(ColourGradient(Colour(0xff71757e), 0, 0, Colour(0xff464b56), 0, 160, false));
        g.fillRect(0, 0, w, 158);
        label(g, {w / 2, 8, w / 2 - 175, 40},
              p.mixer ? "DS BOY FX    /    RECORDER" : "DS BOY    /    WAVE EDITOR", paper, 21);
        if (!p.mixer)
            label(g, {269, 17, w / 2 - 275, 54}, "CHANNEL RACK   /   INSTRUMENT", paper, 18);
        label(g, {386, 90, w / 2 - 388, 55},
              p.armed
                  ? "REC   " + String(p.recording.frames.load() / jmax(1., p.deviceRate.load()), 2) + " s"
                  : String(p.tempo.load(), 1) + " BPM",
              p.armed ? Colours::salmon : paper, 18);
        auto s = p.model.sample;
        label(g, {14, 158, w / 2, 38},
              s ? s->file.getFileName() + "     /     " + String(int(s->rate)) + " Hz     /     " +
                      (s->data.getNumChannels() == 2 ? "STEREO" : "MONO")
              : p.recording.audio ? "STEREO INPUT"
                                  : "NO SAMPLE",
              paper, 16);
        label(
            g, {w / 2, 158, w / 2 - 14, 38},
            s ? "START    " + String((view.hasRegion() ? view.regionFirst : cursor) / s->rate, 3) +
                    " s       LENGTH    " +
                    String(view.hasRegion() ? (view.regionEnd - view.regionFirst) / s->rate : s->duration(),
                           3) +
                    " s"
              : "0:00.000",
            accent, 16);
        auto r = view.getBounds();
        g.setGradientFill(ColourGradient(Colour(0xff3c4252), 0, float(r.getY()), Colour(0xff282e3b), 0,
                                         float(r.getBottom()), false));
        g.fillRect(r);
        for (int i = 1; i < 8; i++) {
            g.setColour(Colours::black.withAlpha(i == 4 ? .35f : .11f));
            g.drawHorizontalLine(r.getY() + r.getHeight() * i / 8, float(r.getX()), float(r.getRight()));
        }
        if (p.recording.audio)
            paintRecording(g, r);
        else if (!s)
            label(g, r.withTrimmedTop(r.getHeight() - 82), "Click to load a sample", muted, 27);
        else {
            Graphics::ScopedSaveState saved(g);
            g.reduceClipRegion(r);
            g.setOrigin(r.getX(), r.getY());
            view.updateEnvelope(r.getWidth());
            int height = r.getHeight();
            int a = view.x(view.regionFirst), b = view.x(view.regionEnd);
            if (view.hasRegion()) {
                g.setColour(accent.withAlpha(.2f));
                g.fillRect(a, 0, b - a, height);
            }
            for (int x = 0; x < r.getWidth(); ++x) {
                auto range = view.envelope[x];
                g.setColour(x >= a && x < b ? paper : accent);
                g.drawVerticalLine(x, height * (.5f - .44f * range.getEnd()),
                                   height * (.5f - .44f * range.getStart()) + 1);
            }
            int previous = -70;
            for (int j = 0; j <= 12; ++j) {
                int x = j * r.getWidth() / 12;
                label(g, {x, height - 24, 76, 22}, String(view.frame(x) / s->rate, 3), muted, 13);
            }
            for (int f : p.model.cuts) {
                int x = view.x(f);
                if (x < 0 || x >= r.getWidth())
                    continue;
                g.setColour(p.theme.current().secondary.withAlpha(.7f));
                g.drawVerticalLine(x, 0, float(height - 26));
                if (x - previous > 42) {
                    g.fillRect(x, 0, 11, 10);
                    previous = x;
                }
            }
            g.setColour(Colours::white);
            int play = p.previewing || p.soundingKey >= 0 ? int(p.head.load() * s->size()) : cursor;
            g.fillRect(view.x(play), 0, 2, height);
        }
        box(g, track, Colour(0xff343a46), 3);
        box(g,
            {track.getX() + roundToInt(view.scroll * track.getWidth()), track.getY() + 3,
             jmax(3, roundToInt(track.getWidth() / view.zoom)), track.getHeight() - 6},
            Colour(0xff596171), 3);
        label(g, {244, h - 46, w - 668, 40}, p.loadingMessage(), accent, 15);
    }
    void mouseDown(const MouseEvent &e) override {
        grabKeyboardFocus();
        sync();
        scrolling = track.contains(e.getPosition());
        if (scrolling) {
            mouseDrag(e);
            return;
        }
        if (!view.getBounds().contains(e.getPosition()))
            return;
        if (!p.model.sample) {
            run(3);
            return;
        }
        cursor = anchor = view.frame(e.x - view.getX());
        view.clearRegion();
        repaint();
    }
    void mouseDrag(const MouseEvent &e) override {
        if (!p.model.sample)
            return;
        if (scrolling)
            view.scroll = jlimit(0., 1. - 1. / view.zoom,
                                 (e.x - track.getX()) / double(track.getWidth()) - .5 / view.zoom);
        else
            view.setRegion(anchor, view.frame(e.x - view.getX()));
        repaint();
    }
    void mouseDoubleClick(const MouseEvent &) override {
        if (p.model.sample)
            run(21);
    }
    void mouseWheelMove(const MouseEvent &e, const MouseWheelDetails &d) override {
        zoomAt(std::exp(d.deltaY * 3), jlimit(0., 1., (e.x - view.getX()) / double(view.getWidth())));
    }
};
