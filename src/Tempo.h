#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

struct TempoEstimate {
    double bpm = 0, confidence = 0, firstBeat = 0;
    int meter = 0, matched = 0;
    bool reliable() const { return bpm > 0 && confidence >= .65 && matched >= 6; }
    double alternative(int octave) const { return std::ldexp(bpm, octave); }
};

struct TapTempo {
    double previous = -1;
    std::array<double, 8> intervals{};
    int count = 0;
    double tap(double now) {
        double gap = now - previous;
        if (previous < 0 || gap > 2400 || gap <= 0) {
            count = 0;
            previous = now;
            return 0;
        }
        if (gap < 100)
            return 0;
        previous = now;
        intervals[count++ % 8] = gap;
        int n = std::min(count, 8);
        auto ordered = intervals;
        std::sort(ordered.begin(), ordered.begin() + n);
        double median = ordered[n / 2], total = 0;
        int accepted = 0;
        for (int i = 0; i < n; i++)
            if (std::abs(ordered[i] - median) <= median * .22) {
                total += ordered[i];
                accepted++;
            }
        return 60000. * accepted / total;
    }
};

// Worker-only. Use the onset strength envelope for periodicity and the original
// frame indices for fitting. Region bounds and the returned phase are absolute.
inline TempoEstimate estimateTempo(const std::vector<float> &flux, const std::vector<int> &hits,
                                   double rate, int hop, int begin, int end,
                                   std::atomic<int> *generation = nullptr, int token = 0,
                                   std::atomic<int> *percent = nullptr) {
    if (rate <= 0 || hop <= 0 || flux.empty())
        return {};
    auto cancelled = [&] { return generation && generation->load() != token; };
    struct Attack {
        double frame, weight;
    };
    std::vector<Attack> events;
    double peak = 0;
    for (int f : hits) {
        if (f < begin || (end > 0 && f >= end) || f < 0 || size_t(f / hop) >= flux.size())
            continue;
        double strength = flux[f / hop];
        if (strength < .025)
            continue;
        peak = std::max(peak, strength);
        if (!events.empty() && f - events.back().frame < .065 * rate) {
            if (strength > events.back().weight)
                events.back() = {double(f), strength};
        } else
            events.push_back({double(f), strength});
    }
    events.erase(
        std::remove_if(events.begin(), events.end(), [peak](Attack a) { return a.weight < .06 * peak; }),
        events.end());
    if (events.size() < 4 || cancelled())
        return {};
    // Sparse autocorrelation of a smoothed onset train, 40 to 200 BPM.
    // Normalise against the entire train to favour the shortest supported pulse.
    std::array<double, 153> correlation{};
    double energy = 0;
    for (auto &a : events) {
        a.weight = std::sqrt(a.weight / peak);
        energy += a.weight * a.weight;
    }
    for (size_t i = 0; i < events.size(); i++) {
        if ((i % 128) == 0) {
            if (cancelled())
                return {};
            if (percent)
                *percent = int(75 * i / events.size());
        }
        for (size_t j = i + 1; j < events.size(); j++) {
            double lag = (events[j].frame - events[i].frame) * 100 / rate;
            if (lag > 155)
                break;
            if (lag < 25)
                continue;
            for (int k = std::max(28, int(lag) - 5); k <= std::min(152, int(lag) + 5); k++) {
                double error = (lag - k) / 1.65;
                correlation[k] += events[i].weight * events[j].weight * std::exp(-.5 * error * error);
            }
        }
    }
    int best = 30;
    for (int k = 31; k <= 150; k++)
        if (correlation[k] > correlation[best] + energy * .012)
            best = k;
    double score = correlation[best] / energy;
    // Reject dense, unstructured onsets whose best lag is barely above the floor.
    auto floorBins = correlation;
    std::nth_element(floorBins.begin() + 30, floorBins.begin() + 90, floorBins.begin() + 151);
    if (score < .24 || score - floorBins[90] / energy < .17)
        return {};
    // Refine using exact inter-onset intervals in the winning peak.
    double weights = 0, intervals = 0;
    for (size_t i = 0; i < events.size(); i++) {
        if (cancelled())
            return {};
        for (size_t j = i + 1; j < events.size(); j++) {
            double delta = events[j].frame - events[i].frame;
            double deviation = 100 * delta / rate - best;
            if (deviation > 4)
                break;
            if (std::abs(deviation) > 4)
                continue;
            double w = events[i].weight * events[j].weight * (5 - std::abs(deviation));
            intervals += w * delta;
            weights += w;
        }
    }
    if (weights <= 0)
        return {};
    double period = intervals / weights;
    if (percent)
        *percent = 85;
    std::array<double, 64> phase{};
    for (auto a : events) {
        int bin = int(std::lround(std::fmod(a.frame, period) * 64 / period));
        for (int k = -3; k <= 3; k++)
            phase[(bin + k + 64) % 64] += a.weight * (4 - std::abs(k));
    }
    double origin =
        period * std::distance(phase.begin(), std::max_element(phase.begin(), phase.end())) / 64.;
    struct Beat {
        double index, frame, weight;
    };
    std::vector<Beat> beats;
    // Match at most one onset per beat. Weighted line fitting avoids accumulating
    // fractional-frame drift and rejects hits far from the pulse.
    for (int pass = 0; pass < 3; pass++) {
        if (cancelled())
            return {};
        beats.clear();
        for (auto a : events) {
            double index = std::round((a.frame - origin) / period);
            if (std::abs(a.frame - origin - index * period) > std::min(.075 * rate, .15 * period))
                continue;
            if (!beats.empty() && beats.back().index == index) {
                if (a.weight > beats.back().weight)
                    beats.back() = {index, a.frame, a.weight};
            } else
                beats.push_back({index, a.frame, a.weight});
        }
        if (beats.size() < 4)
            return {};
        double n = 0, x = 0, y = 0, xx = 0, xy = 0;
        for (auto b : beats) {
            n += b.weight;
            x += b.weight * b.index;
            y += b.weight * b.frame;
            xx += b.weight * b.index * b.index;
            xy += b.weight * b.index * b.frame;
        }
        double slope = (n * xy - x * y) / (n * xx - x * x);
        if (!std::isfinite(slope) || slope < rate * .298 || slope > rate * 1.51)
            return {};
        period = slope;
        origin = (y - x * period) / n;
    }
    double coverage = beats.size() / (1 + beats.back().index - beats.front().index);
    double consistency = double(beats.size()) / events.size();
    double residual = 0;
    for (auto b : beats)
        residual += std::abs(b.frame - origin - b.index * period);
    residual /= beats.size() * period;
    if (coverage < .4 || consistency < .23 || residual > .048)
        return {};
    double confidence =
        std::min(1., (.5 * score + .3 * coverage + .2 * consistency) * std::min(1., beats.size() / 7.));
    if (confidence < .28)
        return {};
    double first = std::max(double(begin), origin + beats.front().index * period);
    // A recurring accent needs at least three observations before a meter hint.
    int meter = 0;
    double strongest = .13;
    for (int cycle : {3, 4}) {
        std::array<double, 4> sums{}, counts{};
        for (auto b : beats) {
            int slot = int(b.index - beats.front().index) % cycle;
            sums[slot] += b.weight;
            counts[slot]++;
        }
        double high = 0, mean = 0;
        bool enough = true;
        for (int k = 0; k < cycle; k++) {
            if (counts[k] < 3) {
                enough = false;
                break;
            }
            double level = sums[k] / counts[k];
            mean += level / cycle;
            high = std::max(high, level);
        }
        if (enough && high - mean > strongest) {
            strongest = high - mean;
            meter = cycle;
        }
    }
    if (percent)
        *percent = 100;
    return {60 * rate / period, confidence, first / rate, meter, int(beats.size())};
}
