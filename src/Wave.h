struct Wave : Component {
    Processor &p;
    double zoom = 1, scroll = 0;
    int selected = 0, moving = -1, snap = 1;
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
    void paint(Graphics &g) override {
        g.fillAll(ink);
        auto &m = p.model;
        if (!m.sample) {
            label(g, getLocalBounds(), "DROP  /  WAV   AIFF   MP3   FLAC   OGG", mint, 20);
            return;
        }
        auto &s = *m.sample;
        auto &cuts = m.cuts;
        int h = getHeight(), w = getWidth();
        selected = jlimit(0, int(cuts.size()) - 2, selected);
        g.setColour(mint.withAlpha(.12f));
        g.fillRect(x(cuts[selected]), 0, x(cuts[selected + 1]) - x(cuts[selected]), h);
        g.setColour(panel);
        for (double t = m.offset; t < s.duration(); t += 60 / m.tempo)
            g.drawVerticalLine(x(t * s.rate), 0, float(h));
        for (int i = 0; i < w; i++) {
            int a = frame(i) / int(s.rate / 100), b = frame(i + 1) / int(s.rate / 100);
            float level = *std::max_element(s.peaks.begin() + a, s.peaks.begin() + b + 1) * h * .39f;
            g.setColour(i >= x(cuts[selected]) && i < x(cuts[selected + 1]) ? mint : violet);
            g.drawVerticalLine(i, h * .5f - level, h * .5f + level + 1);
        }
        g.setColour(Colours::orange);
        for (auto i : s.hits)
            g.drawVerticalLine(x(i), h - 8.f, float(h));
        for (int i = 0; i < int(cuts.size()) - 1; i++) {
            int k = x(cuts[i]);
            g.setColour(muted);
            g.drawVerticalLine(k, 0, float(h));
            if (k >= 0 && k < w)
                label(g, {k, 1, 32, 18}, String(i + 1), paper, 11);
        }
        g.setColour(paper);
        g.drawVerticalLine(x(p.head * s.size()), 0, float(h));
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
        p.send({60, 1, selected});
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
        p.send({60, 0});
    }
};
