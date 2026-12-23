struct Wave : Component {
    Processor &p;
    double zoom = 1, scroll = 0;
    int selected = 0, moving = -1, snap = 1;
    int previewKey = -1;
    bool edit = false;
    int regionAnchor = -1, regionFirst = 0, regionEnd = 0;
    bool hasRegion() const { return regionEnd > regionFirst; }
    void clearRegion() {
        regionAnchor = -1;
        regionFirst = regionEnd = 0;
    }
    void setRegion(int a, int b) {
        if (!p.model.sample || a == b) {
            regionFirst = regionEnd = 0;
            return;
        }
        regionFirst = jlimit(0, p.model.sample->size(), jmin(a, b));
        regionEnd = jlimit(0, p.model.sample->size(), jmax(a, b) + 1);
    }
    struct Arrangement {
        std::vector<int> cuts;
        int selected, bank;
        std::weak_ptr<Sample> source;
    };
    std::vector<Arrangement> undo, redo;
    bool zero = false;
    std::function<double()> gridBeats = [] { return 1.; };
    explicit Wave(Processor &proc) : p(proc) {}
    Arrangement snapshot() const { return {p.model.cuts, selected, p.model.bank, p.model.sample}; }
    void remember(Arrangement state) {
        if (undo.size() >= 64)
            undo.erase(undo.begin());
        undo.push_back(std::move(state));
        redo.clear();
    }
    void remember() { remember(snapshot()); }
    void history(bool back) {
        auto &a = back ? undo : redo;
        auto &b = back ? redo : undo;
        if (a.empty() || !p.model.sample || a.back().source.lock() != p.model.sample)
            return;
        b.push_back(snapshot());
        auto state = std::move(a.back());
        a.pop_back();
        p.model.cuts = std::move(state.cuts);
        selected = state.selected;
        p.model.bank = state.bank;
        moving = -1;
        p.publish();
    }
    int snapped(int pos) const {
        auto &m = p.model;
        double step = m.beatFrames() * gridBeats();
        pos = m.snap(pos, snap, step);
        return zero && snap != 4 ? m.snap(pos, 4, step) : pos;
    }
    bool insertAt(int pos) {
        auto &c = p.model.cuts;
        if (!p.model.sample || c.size() > sliceLimit)
            return false;
        pos = snapped(pos);
        auto it = std::lower_bound(c.begin(), c.end(), pos);
        if (it == c.begin() || it == c.end() || *it == pos)
            return false;
        remember();
        selected = int(it - c.begin());
        c.insert(it, pos);
        p.model.bank = selected / 21;
        p.publish();
        return true;
    }
    bool eraseAt(int i) {
        auto &c = p.model.cuts;
        if (i < 1 || i >= int(c.size()) - 1)
            return false;
        remember();
        c.erase(c.begin() + i);
        selected = i - 1;
        p.model.bank = selected / 21;
        p.publish();
        return true;
    }
    std::weak_ptr<Sample> dragSource;
    int original = 0;
    void beginMove(int i) {
        if (i < 1 || i >= int(p.model.cuts.size()) - 1)
            return;
        dragSource = p.model.sample;
        moving = i;
        original = p.model.cuts[i];
    }
    void dragTo(int pos) {
        auto &c = p.model.cuts;
        if (dragSource.lock() != p.model.sample || moving < 1 || moving >= int(c.size()) - 1)
            return;
        int target = snapped(pos);
        if (target > c[moving - 1] && target < c[moving + 1])
            c[moving] = target;
    }
    void finishMove() {
        auto &c = p.model.cuts;
        if (dragSource.lock() == p.model.sample && moving > 0 && moving < int(c.size()) - 1 &&
            original != c[moving]) {
            auto before = snapshot();
            before.cuts[moving] = original;
            remember(std::move(before));
            selected = moving;
            p.model.bank = selected / 21;
            p.publish();
        }
        moving = -1;
    }
    int x(double f) const { return int((f / p.model.sample->size() - scroll) * zoom * getWidth()); }
    int frame(int pixel) const {
        return jlimit(0, p.model.sample->size() - 1,
                      int((scroll + pixel / (zoom * getWidth())) * p.model.sample->size()));
    }
    std::vector<Range<float>> envelope;
    std::weak_ptr<Sample> source;
    double previousZoom = 0, previousScroll = 0;
    void updateEnvelope(int width) {
        auto sample = p.model.sample;
        if (source.lock() == sample && previousZoom == zoom && previousScroll == scroll &&
            int(envelope.size()) == width)
            return;
        source = sample;
        previousZoom = zoom;
        previousScroll = scroll;
        envelope.resize(size_t(width));
        int hop = int(sample->rate / 100);
        for (int col = 0; col < width; col++) {
            int start = frame(col), finish = jmax(start + 1, frame(col + 1));
            if (finish - start <= hop) {
                auto region = sample->data.findMinMax(0, start, finish - start);
                if (sample->data.getNumChannels() == 2)
                    region = region.getUnionWith(sample->data.findMinMax(1, start, finish - start));
                envelope[col] = region;
            } else {
                float peak = *std::max_element(sample->peaks.begin() + start / hop,
                                               sample->peaks.begin() + (finish - 1) / hop + 1);
                envelope[col] = {-peak, peak};
            }
        }
    }
    void paint(Graphics &g) override {
        g.fillAll(ink);
        auto &m = p.model;
        int h = getHeight(), w = getWidth();
        if (w < 1)
            return;
        for (int i = 1; i < 8; i++) {
            g.setColour(panel);
            g.drawHorizontalLine(h * i / 8, 0, float(w));
        }
        if (!m.sample) {
            label(g, getLocalBounds().translated(0, -12), "DROP A SAMPLE OR PRESS LOAD",
                  p.theme.current().primary, 20);
            label(g, getLocalBounds().translated(0, 14), "WAV     AIFF     MP3     FLAC     OGG", muted,
                  13);
            return;
        }
        auto &s = *m.sample;
        auto &cuts = m.cuts;
        selected = jlimit(0, int(cuts.size()) - 2, selected);
        int left = x(cuts[selected]), right = x(cuts[selected + 1]);
        g.setColour(p.theme.current().primary.withAlpha(.1f));
        g.fillRect(left, 0, right - left, h);
        int previous = -60;
        for (double t = m.offset; t < s.duration(); t += 60 / m.tempo) {
            int k = x(t * s.rate);
            if (k < 0)
                continue;
            if (k > w)
                break;
            g.setColour(muted.withAlpha(.28f));
            g.drawVerticalLine(k, 20, float(h));
            if (k - previous > 58) {
                label(g, {k, h - 19, 55, 16}, String(t, 2) + "s", muted, 11);
                previous = k;
            }
        }
        updateEnvelope(w);
        for (int i = 0; i < w; i++) {
            auto level = envelope[i];
            float mid = h * .5f;
            g.setColour(i >= left && i < right ? p.theme.current().primary : p.theme.current().secondary);
            g.drawVerticalLine(i, mid - jlimit(-1.f, 1.f, level.getEnd()) * h * .37f,
                               mid - jlimit(-1.f, 1.f, level.getStart()) * h * .37f + 1);
        }
        g.setColour(Colours::orange);
        for (int hit : s.hits)
            g.drawVerticalLine(x(hit), h - 5.f, float(h));
        previous = -40;
        for (int i = 0; i < int(cuts.size()) - 1; i++) {
            int k = x(cuts[i]);
            if (k < 0)
                continue;
            if (k >= w)
                break;
            auto colour = i == selected ? p.theme.current().primary
                                        : p.theme.current().secondary.interpolatedWith(muted, .45f);
            g.setColour(colour);
            g.drawVerticalLine(k, 0, float(h));
            if (k - previous >= 36 || i == selected) {
                box(g, {k, 0, 34, 17}, colour, 2);
                label(g, {k, 0, 34, 17}, String(i + 1), ink, 11);
                previous = k;
            }
        }
        if (hasRegion()) {
            int start = x(regionFirst), finish = x(regionEnd);
            g.setColour(Colours::orange.withAlpha(.19f));
            g.fillRect(start, 0, finish - start, h);
            g.setColour(Colours::orange);
            g.drawVerticalLine(start, 0, float(h));
            g.drawVerticalLine(finish, 0, float(h));
            int pos = jlimit(0, jmax(0, w - 160), start);
            box(g, {pos, 21, 160, 20}, ink, 3);
            label(g, {pos, 21, 160, 20},
                  "BPM RANGE   " + String((regionEnd - regionFirst) / s.rate, 2) + "s", Colours::orange,
                  12);
        }
        if (p.playing || p.previewing || p.soundingKey.load() >= 0) {
            int play = x(p.playing ? int(p.labTime.load() * s.rate) : int(p.head * s.size()));
            g.setColour(p.theme.current().highlight);
            g.fillRect(play, 0, 2, h);
            g.fillRect(play - 3, 0, 8, 5);
        }
    }
    void mouseWheelMove(const MouseEvent &e, const MouseWheelDetails &d) override {
        double u = e.position.x / getWidth(), old = zoom;
        if (e.mods.isShiftDown())
            scroll -= d.deltaY / zoom;
        else
            zoom = jlimit(1., 128., zoom * pow(2., d.deltaY * 3));
        scroll = jlimit(0., 1 - 1 / zoom, scroll + u / old - u / zoom);
    }
    void mouseDown(const MouseEvent &e) override {
        auto &m = p.model;
        if (!m.sample)
            return;
        auto &c = m.cuts;
        int f = frame(e.x);
        clearRegion();
        if (e.mods.isAltDown()) {
            regionAnchor = f;
            return;
        }
        if (edit) {
            if (e.mods.isShiftDown()) {
                insertAt(f);
                return;
            }
            int nearest = 0, delta = 6;
            for (int i = 1; i < int(c.size()) - 1; i++) {
                int distance = std::abs(x(c[i]) - e.x);
                if (distance < delta) {
                    nearest = i;
                    delta = distance;
                }
            }
            if (nearest) {
                if (e.mods.isRightButtonDown())
                    eraseAt(nearest);
                else
                    beginMove(nearest);
                return;
            }
        }
        selected = int(std::upper_bound(c.begin(), c.end(), f) - c.begin()) - 1;
        if (m.bank != selected / 21) {
            m.bank = selected / 21;
            p.publish();
        }
        previewKey = 128;
        for (int k = 60; k < 96; k++)
            if (mapping(k) > 0 && mapping(k) + m.bank * 21 == selected + 1)
                previewKey = k;
        p.send({previewKey, 1, selected});
    }
    void mouseDrag(const MouseEvent &e) override {
        if (regionAnchor >= 0 && p.model.sample) {
            setRegion(regionAnchor, frame(e.x));
            return;
        }
        if (moving > 0 && p.model.sample)
            dragTo(frame(e.x));
    }
    void mouseUp(const MouseEvent &) override {
        regionAnchor = -1;
        finishMove();
        if (previewKey >= 0)
            p.send({previewKey, 0});
        previewKey = -1;
    }
};
