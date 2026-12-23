struct Project {
    std::shared_ptr<Sample> sample;
    File collected;
    File sourceFile() const { return collected == File() ? sample->file : collected; }
    std::vector<int> cuts;
    std::vector<Note> notes;
    double tempo = 120, offset = 0;
    int bank = 0;
    uint64 revision = 0;
    int snap(int p, int mode, double step) const {
        auto &s = *sample;
        if (mode == 2)
            p = int(offset * s.rate + round((p - offset * s.rate) / step) * step);
        if (mode == 3 && !s.hits.empty()) {
            auto it = std::lower_bound(s.hits.begin(), s.hits.end(), p);
            if (it == s.hits.end())
                return s.hits.back();
            return it == s.hits.begin() || *it - p < p - it[-1] ? *it : it[-1];
        }
        if (mode == 4)
            for (int d = 0; d < 512; d++)
                for (int x : {p + d, p - d})
                    if (s.at(0, x - 1) * s.at(0, x) <= 0)
                        return x;
        return p;
    }
    void chop(int mode, int count, double beats, double minimum, double maximum, float sensitivity,
              int snapping) {
        auto &s = *sample;
        cuts = {0};
        bank = 0;
        double step = s.rate * 60 / tempo * beats;
        std::vector<int> candidates;
        if (mode == 1 || mode == 8) {
            for (int h : s.hits)
                if (s.flux[h / int(s.rate / 100)] > sensitivity)
                    candidates.push_back(h);
            if (mode == 8)
                for (double i = offset * s.rate; i < s.size(); i += step)
                    candidates.push_back(snap(int(i), 3, step));
        } else if (mode == 5 || mode == 7) {
            for (int i = 1; i < count; i++)
                candidates.push_back(int(double(s.size()) * i / count));
        } else
            for (double i = offset * s.rate; i < s.size() && candidates.size() < 8192; i += step)
                candidates.push_back(int(i));
        std::sort(candidates.begin(), candidates.end());
        candidates.push_back(s.size());
        for (int x : candidates) {
            int p = x == s.size() ? x : snap(x, snapping, step);
            if (p < 0 || p > s.size())
                continue;
            while (maximum > 0 && p - cuts.back() > maximum * s.rate && cuts.size() < 8192)
                cuts.push_back(cuts.back() + int(maximum * s.rate));
            if (p < s.size() && p - cuts.back() >= minimum * s.rate && s.size() - p >= minimum * s.rate &&
                cuts.size() < 8192)
                cuts.push_back(p);
        }
        cuts.push_back(s.size());
    }
};
