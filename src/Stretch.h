// Waveform-similarity overlap-add for random-access sample playback.
// The voice owns the musical timeline. Both channels share these two read heads.
struct Stretch {
    double current = 0, previous = 0, mix = 1;
    int frame = 0, hop = 0;

    void advance(const Sample &sample, int begin, int length, double timeline, double step,
                 double outputRate) {
        if (!hop) {
            hop = jmax(1, int(.018 * outputRate + .5));
            previous = current = timeline;
            frame = 0;
        } else if (frame == hop) {
            previous = current;
            current = align(sample, begin, length, timeline, step);
            frame = 0;
        }
        const double u = double(frame++) / hop;
        mix = u * u * (3 - 2 * u);
    }

    double align(const Sample &sample, int begin, int length, double desired, double step) const {
        // Compare a fixed number of phase landmarks, independent of sample length.
        // Keep a complete incoming overlap inside the trim wherever possible.
        const double reach = step * (2 * hop - 1);
        const double low = jlimit(0., double(length - 1), -reach);
        const double high = jlimit(0., double(length - 1), length - 1 - reach);
        if (low >= high || std::abs(current - desired) < .000001)
            return desired;
        const double centre = jlimit(low, high, desired);
        const double radius = jmin(sample.rate * .006, (high - low) * .5);
        if (radius < 1)
            return centre;
        const double left = jmax(low, centre - radius), right = jmin(high, centre + radius);
        const int channel = sample.analysisChannel;
        constexpr int points = 16;
        int offsets[points];
        float reference[points];
        for (int i = 0; i < points; ++i) {
            offsets[i] = int(step * hop * (i + .25 * (i % 3)) / points);
            int pos = int(current) + offsets[i];
            if (pos < 0 || pos >= length)
                return centre;
            reference[i] = sample.at(channel, begin + pos);
        }
        double best = centre, cost = std::numeric_limits<double>::max();
        auto compare = [&](double candidate) {
            if (candidate < left || candidate > right)
                return;
            const int index = int(candidate);
            double error = 0, energy = 1.e-12;
            for (int i = 0; i < points; ++i) {
                const double a = reference[i], b = sample.at(channel, begin + index + offsets[i]);
                error += (a - b) * (a - b);
                energy += a * a + b * b;
            }
            const double distance = (candidate - centre) / radius;
            const double score = error / energy + .002 * distance * distance;
            if (score < cost) {
                best = candidate;
                cost = score;
            }
        };
        compare(centre);
        const double stride = jmax(1., radius / 32);
        for (int i = 1; i <= 32; ++i) {
            compare(centre + i * stride);
            compare(centre - i * stride);
        }
        const double coarse = best;
        for (int i = -8; i <= 8; ++i)
            compare(coarse + i * stride / 8);
        return best;
    }

    // Reflect around trim edges instead of leaking the opposite end of a one-shot.
    static double inside(double pos, double length) {
        if (length <= 1)
            return 0;
        if (pos >= 0 && pos < length)
            return pos;
        const double edge = length - 1;
        return edge - std::abs(std::remainder(pos - edge, 2 * edge));
    }
};
