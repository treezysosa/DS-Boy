struct Wave : Component {
    Processor &p;
    double zoom = 1, scroll = 0;
    int selected = 0, moving = -1, snap = 1;
    int previewKey = -1;
    bool edit = false;
    std::vector<std::vector<int>> undo, redo;
    explicit Wave(Processor &proc) : p(proc) {}
    void remember() {
        undo.push_back(p.model.cuts);
        redo.clear();
    }
    void history(bool back) {
        auto &a = back ? undo : redo;
        auto &b = back ? redo : undo;
        if (a.empty())
            return;
        b.push_back(p.model.cuts);
        p.model.cuts = a.back();
        a.pop_back();
        selected = 0;
        p.publish();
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
            label(g, getLocalBounds().translated(0, -12), "DROP A SAMPLE OR PRESS LOAD", mint, 20);
            label(g, getLocalBounds().translated(0, 14), "WAV     AIFF     MP3     FLAC     OGG", muted,
                  13);
            return;
        }
        auto &s = *m.sample;
        auto &cuts = m.cuts;
        selected = jlimit(0, int(cuts.size()) - 2, selected);
        int left = x(cuts[selected]), right = x(cuts[selected + 1]);
        g.setColour(mint.withAlpha(.1f));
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
            g.setColour(i >= left && i < right ? mint : violet);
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
            auto colour = i == selected ? mint : muted;
            g.setColour(colour);
            g.drawVerticalLine(k, 0, float(h));
            if (k - previous >= 36 || i == selected) {
                box(g, {k, 0, 34, 17}, colour, 2);
                label(g, {k, 0, 34, 17}, String(i + 1), ink, 11);
                previous = k;
            }
        }
        if (p.previewing || p.soundingKey.load() >= 0) {
            int play = x(p.head * s.size());
            g.setColour(paper);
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
        selected = int(std::upper_bound(c.begin(), c.end(), f) - c.begin()) - 1;
        if (edit) {
            for (int i = 1; i < int(c.size()) - 1; i++)
                if (abs(x(c[i]) - e.x) < 6) {
                    remember();
                    if (e.mods.isRightButtonDown()) {
                        c.erase(c.begin() + i);
                        selected = i - 1;
                        p.publish();
                    } else
                        moving = i;
                    return;
                }
            if (e.mods.isShiftDown()) {
                f = m.snap(f, snap, m.sample->rate * 60 / m.tempo);
                if (f > c[selected] && f < c[selected + 1]) {
                    remember();
                    c.insert(c.begin() + selected + 1, f);
                    p.publish();
                }
                return;
            }
        }
        previewKey = 128;
        for (int k = 60; k < 96; k++)
            if (mapping(k) > 0 && mapping(k) + m.bank * 21 == selected + 1)
                previewKey = k;
        p.send({previewKey, 1, selected});
    }
    void mouseDrag(const MouseEvent &e) override {
        if (moving < 1)
            return;
        auto &m = p.model;
        auto &c = m.cuts;
        if (moving + 1 < int(c.size()))
            c[moving] = jlimit(c[moving - 1] + 1, c[moving + 1] - 1,
                               m.snap(frame(e.x), snap, m.sample->rate * 60 / m.tempo));
    }
    void mouseUp(const MouseEvent &) override {
        if (moving > 0)
            p.publish();
        moving = -1;
        if (previewKey >= 0)
            p.send({previewKey, 0});
        previewKey = -1;
    }
};
