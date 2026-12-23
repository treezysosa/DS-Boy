#pragma once
enum class ChopMode { transient = 1, beat, bar, grid, equal, bpm, custom, smart };
struct ChopOptions {
    ChopMode method = ChopMode::equal;
    int bars = 4, perBar = 4, meter = 4, division = 2;
    double minimum = .04, maximum = 0, duration = 0;
    float threshold = .08f;
    int snap = 1;
    bool triplet = false, zero = false;
    double quantize = 0;
    double divisionBeats() const {
        return std::ldexp(1., 2 - jlimit(1, 5, division)) * (triplet ? 2. / 3 : 1.);
    }
};
constexpr int sliceLimit = 8192;
struct Project {
    double phraseStart = 0, phraseEnd = 0;
    std::shared_ptr<Sample> sample;
    File collected;
    File sourceFile() const { return collected == File() ? sample->file : collected; }
    std::vector<int> cuts;
    std::vector<Note> notes;
    double tempo = 120, offset = 0;
    int bank = 0;
    uint64 revision = 0;
    double beatFrames() const { return sample->rate * 60 / tempo; }
    int snap(int p, int mode, double step) const {
        auto &s = *sample;
        if (mode == 2 && step > 0) {
            double origin = offset * s.rate;
            return jlimit(0, s.size(), int(std::lround(origin + std::round((p - origin) / step) * step)));
        }
        if (mode == 3 && !s.hits.empty()) {
            auto it = std::lower_bound(s.hits.begin(), s.hits.end(), p);
            if (it == s.hits.end())
                return s.hits.back();
            return it == s.hits.begin() || *it - p < p - it[-1] ? *it : it[-1];
        }
        if (mode == 4) {
            int channel = s.analysisChannel;
            int radius = jmin(512, int(s.rate * .005));
            for (int d = 0; d <= radius; d++)
                for (int x : {p - d, p + d})
                    if (x > 0 && x < s.size() && s.at(channel, x - 1) * s.at(channel, x) <= 0)
                        return x;
        }
        return p;
    }
    // Build locally. A rejected request must leave the old arrangement intact.
    bool chop(const ChopOptions &o) {
        if (!sample || sample->size() < 1 || o.perBar < 1 || o.bars < 1 || o.meter < 1 || tempo <= 0)
            return false;
        const auto &s = *sample;
        int end = s.size(), minGap = jmax(1, int(std::ceil(o.minimum * s.rate)));
        int maxGap = o.maximum > 0 ? int(std::floor(o.maximum * s.rate)) : end;
        if (maxGap < 1 || (maxGap < minGap && end > maxGap))
            return false;
        double beat = beatFrames(), grid = beat * o.divisionBeats();
        std::vector<int> points;
        auto add = [&](int pos) {
            if (pos <= 0 || pos >= end)
                return;
            if (o.snap == 3)
                pos = snap(pos, 3, grid);
            if (o.snap == 2 || o.quantize > 0) {
                double strength = o.snap == 2 ? 1 : o.quantize;
                pos += int(std::lround(strength * (snap(pos, 2, grid) - pos)));
            }
            if (o.zero || o.snap == 4)
                pos = snap(pos, 4, grid);
            if (pos > 0 && pos < end)
                points.push_back(pos);
        };
        using M = ChopMode;
        if (o.method == M::transient || o.method == M::smart) {
            int hop = int(s.rate / 100);
            for (int hit : s.hits) {
                int frame = hit / hop;
                if (frame >= int(s.flux.size()))
                    continue;
                float score = s.flux[frame];
                if (o.method == M::smart) {
                    // Favor onsets near the musical pulse and after a quiet gap.
                    int distance = std::abs(snap(hit, 2, grid) - hit);
                    if (distance < grid * .12)
                        score *= 1.5f;
                    if (frame >= 6 && frame < int(s.peaks.size()) &&
                        *std::max_element(s.peaks.begin() + frame - 6, s.peaks.begin() + frame) < .035f)
                        score *= 2;
                }
                if (score >= o.threshold)
                    add(hit);
            }
            if (o.method == M::smart)
                for (int frame : s.transitions)
                    add(frame);
        } else if (o.method == M::equal || (o.method == M::custom && o.duration == 0)) {
            int count = o.perBar * (o.method == M::equal ? o.bars : 1);
            if (count > sliceLimit)
                return false;
            for (int n = 1; n < count; n++)
                add(int(std::lround(double(end) * n / count)));
        } else {
            double step = grid, origin = offset * s.rate;
            if (o.method == M::bar)
                step = beat * o.meter;
            if (o.method == M::grid)
                step = beat * o.meter / o.perBar * (o.triplet ? 2. / 3 : 1.);
            if (o.method == M::beat)
                step = beat * (o.triplet ? 2. / 3 : 1.);
            if (o.method == M::custom) {
                origin = 0;
                step = s.rate * o.duration;
            }
            if (step < 1 || (end - origin) / step > sliceLimit)
                return false;
            for (int n = 0; origin + n * step < end; n++) {
                int pos = int(std::lround(origin + n * step));
                if (o.method == M::beat && pos > 0) {
                    int attack = snap(pos, 3, step);
                    if (std::abs(attack - pos) <= jmin(.08 * s.rate, .2 * step))
                        pos = attack;
                }
                add(pos);
            }
        }
        std::sort(points.begin(), points.end());
        std::vector<int> result{0};
        // Balance subdivisions when enforcing a maximum, avoiding a tiny remainder.
        auto append = [&](int target) {
            int from = result.back(), gap = target - from;
            int parts = (gap + maxGap - 1) / maxGap;
            if (parts < 1 || int(result.size()) - 1 + parts > sliceLimit)
                return false;
            if (parts > 1 && gap / parts < minGap)
                return false;
            for (int i = 1; i <= parts; i++)
                result.push_back(from + int(int64(gap) * i / parts));
            return true;
        };
        for (int pos : points) {
            if (pos - result.back() < minGap || end - pos < minGap)
                continue;
            if (!append(pos))
                return false;
        }
        if (!append(end))
            return false;
        cuts = std::move(result);
        bank = 0;
        return true;
    }
};
