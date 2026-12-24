#include "Tempo.h"
// Retained for lossless legacy project round trips.
struct Note {
    int key;
    double start, length;
    int velocity = 100;
    float confidence = 1;
};
struct Sample {
    File file;
    String audioId;
    TempoEstimate detected;
    int analysisChannel = 0;
    AudioBuffer<float> data;
    double rate = 44100, bpm = 0, confidence = 0;
    std::vector<float> peaks, flux;
    std::vector<int> hits, transitions;
    int size() const { return data.getNumSamples(); }
    double duration() const { return size() / rate; }
    float at(int c, int i) const {
        return data.getSample(jmin(c, data.getNumChannels() - 1), jlimit(0, size() - 1, i));
    }
    bool analyse(ThreadPoolJob *job, int begin, int end, std::atomic<int> &progress,
                 std::atomic<int> *generation = nullptr, int token = 0) {
        int hop = int(rate / 100), frames = (size() + hop - 1) / hop;
        dsp::FFT fft(12);
        std::array<float, 8192> buf{};
        std::array<float, 2048> prev{};
        std::array<float, 4096> window{};
        for (int k = 0; k < 4096; k++)
            window[k] = float(.5 - .5 * cos(k * MathConstants<double>::twoPi / 4096));
        peaks.reserve(frames);
        flux.reserve(frames);
        float last = 0;
        for (int i = 0; i < frames; i++) {
            if (job->shouldExit() || (generation && generation->load() != token))
                return false;
            progress = 30 + 68 * i / frames;
            int p = i * hop;
            float peak = 0;
            for (int k = 0; k < hop; k++)
                peak = jmax(peak, std::abs(at(0, p + k)), std::abs(at(1, p + k)));
            peaks.push_back(peak);
            std::fill(buf.begin(), buf.end(), 0);
            for (int k = 0; k < 4096 && p + k < size(); k++)
                buf[k] = at(analysisChannel, p + k) * window[k];
            fft.performFrequencyOnlyForwardTransform(buf.data(), true);
            float change = 0;
            for (int k = 1; k < 2048; k++) {
                change += jmax(0.f, buf[k] - prev[k]);
                prev[k] = buf[k];
            }
            flux.push_back(change / 4096 + jmax(0.f, peak - last));
            last = peak;
        }
        // Local flux peaks supply attacks. Move the boundary to the rising edge
        // within the analysis frame, including stereo attacks on either channel.
        int quiet = 0;
        for (int i = 0; i < frames; i++) {
            if (job->shouldExit() || (generation && generation->load() != token))
                return false;
            bool onset = peaks[i] > .001f && flux[i] > .025f && (i == 0 || flux[i] > flux[i - 1]) &&
                         (i + 1 == frames || flux[i] >= flux[i + 1]);
            bool phrase = quiet >= 8 && peaks[i] > .025f;
            quiet = peaks[i] < .015f ? quiet + 1 : 0;
            bool change = i >= 12 && i + 4 < frames && peaks[i] > .04f && peaks[i - 1] < peaks[i] * .65f &&
                          *std::min_element(peaks.begin() + i, peaks.begin() + i + 4) >
                              1.6f * *std::max_element(peaks.begin() + i - 12, peaks.begin() + i);
            if (!onset && !phrase && !change)
                continue;
            int start = i * hop;
            float gate = peaks[i] * .12f;
            for (int k = start; k < jmin(start + hop, size()); k++) {
                if (jmax(std::abs(at(0, k)), std::abs(at(1, k))) >= gate) {
                    start = k;
                    break;
                }
            }
            if (onset)
                hits.push_back(start);
            if (phrase || change)
                transitions.push_back(start);
        }
        progress = 99;
        detected = estimateTempo(flux, hits, rate, hop, begin, end, generation, token);
        bpm = detected.bpm;
        confidence = detected.confidence;
        return true;
    }
};
