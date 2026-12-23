#pragma once
struct TempoEstimate {
    double bpm = 0, confidence = 0;
};
inline TempoEstimate estimateTempo(const std::vector<float> &flux, const std::vector<int> &hits,
                                   double rate, int hop, int begin, int end,
                                   std::atomic<int> *generation = nullptr, int token = 0,
                                   std::atomic<int> *percent = nullptr) {
    const int frames = int(flux.size());
    double bpm = 0;
    int a = begin / hop, b = end > 0 ? jmin(frames, end / hop) : frames;
    double maxScore = 0;
    for (int lag = 30; lag <= 150 && lag * 3 < b - a; lag++) {
        if (generation && generation->load() != token)
            return {};
        if (percent)
            *percent = (lag - 30) * 100 / 121;
        double total = 0, energy = .00001;
        for (int i = a + lag; i < b; i++) {
            double x = flux[i], y = flux[i - lag];
            total += 2 * x * y;
            energy += x * x + y * y;
        }
        double s = total / energy;
        if (s > maxScore + .015) {
            maxScore = s;
            bpm = 60 * rate / (hop * lag);
        }
    }
    const double confidence = maxScore;
    auto count = std::lower_bound(hits.begin(), hits.end(), b * hop) -
                 std::lower_bound(hits.begin(), hits.end(), a * hop);
    if (maxScore < .22 || count < 3)
        bpm = 0;
    return {bpm, confidence};
}
