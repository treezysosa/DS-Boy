#pragma once
// Offline normalized difference detector. Reuse the FFT's strongest partial to
// flag weak subharmonic matches. No allocations or lookups in the audio engine.
struct PitchFrame {
    int key = -1;
    float confidence = 0;
};
inline PitchFrame detectPitch(const float *source, int available, double rate, double partial) {
    const int stride = std::max(1, int(rate / 12000));
    const double hz = rate / stride;
    const int window = int(hz * .03);
    const int limit = std::min({int(hz / 32), available / stride - window, 767});
    if (limit < 8)
        return {};
    std::array<float, 1536> x{};
    for (int i = 0; i < window + limit; ++i) {
        float sum = 0;
        for (int j = 0; j < stride; ++j)
            sum += source[i * stride + j];
        x[i] = sum / stride;
    }
    std::array<double, 768> diff{};
    double total = 0;
    int best = 0;
    for (int lag = 1; lag <= limit; ++lag) {
        double d = 0;
        for (int k = 0; k < window; ++k) {
            const double delta = x[k] - x[k + lag];
            d += delta * delta;
        }
        total += d;
        diff[lag] = total > 1.e-10 ? lag * d / total : 1.;
        const int t = lag - 1;
        if (t < std::max(2, int(hz / 2100)))
            continue;
        if (diff[t] <= diff[t - 1] && diff[t] < diff[lag]) {
            if (!best || diff[t] < diff[best])
                best = t;
            if (diff[t] < .12)
                break;
        }
    }
    if (!best || diff[best] > .39)
        return {};
    const double a = diff[best - 1], b = diff[best], c = diff[best + 1];
    const double offset = std::clamp(.5 * (a - c) / std::max(1.e-12, a + c - 2 * b), -.5, .5);
    const double fundamental = hz / (best + offset);
    const double pitch = 69 + 12 * std::log2(fundamental / 440.);
    const int key = int(std::round(pitch));
    if (key < 24 || key > 96)
        return {};
    const double ratio = partial / fundamental;
    const double support = ratio < .65 || std::abs(ratio - std::round(ratio)) > .24 ? .75 : 1.;
    return {key, float((1. - b) * support * (1. - .45 * std::abs(pitch - key)))};
}
