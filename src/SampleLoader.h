#pragma once
constexpr int maxFrames = 60000000;
inline bool supportedAudio(const File &file) {
    return file.hasFileExtension("wav;wave;aif;aiff;flac;ogg;mp3");
}
inline String formatProblem(int64 frames, int channels, double rate) {
    if (frames <= 0)
        return "Empty audio file";
    if (frames > maxFrames)
        return "Too long: maximum 60 million frames";
    if (channels < 1 || channels > 2)
        return "Choose a mono or stereo sample";
    if (!std::isfinite(rate) || rate < 8000 || rate > 384000)
        return "Supported sample rates: 8 to 384 kHz";
    return {};
}
// A job owns all decode buffers until a complete result reaches the message thread.
inline std::shared_ptr<Sample> loadSample(const File &file, ThreadPoolJob &job, int begin, int end,
                                          std::atomic<int> &progress, std::atomic<int> &generation,
                                          int token, String *error = nullptr) {
    auto cancelled = [&] { return generation.load() != token || job.shouldExit(); };
    auto fail = [&](String why) -> std::shared_ptr<Sample> {
        if (error)
            *error = why;
        return {};
    };
    if (cancelled())
        return {};
    if (!file.existsAsFile())
        return fail("Missing file: " + file.getFileName() + " / LOAD to locate");
    if (!supportedAudio(file))
        return fail("Choose WAV, AIFF, FLAC, OGG or MP3");
    try {
        AudioFormatManager formats;
        formats.registerBasicFormats();
        std::unique_ptr<AudioFormatReader> reader(formats.createReaderFor(file.createInputStream()));
        if (!reader)
            return fail("Unreadable or damaged audio: " + file.getFileName());
        auto problem = formatProblem(reader->lengthInSamples, int(reader->numChannels), reader->sampleRate);
        if (problem.isNotEmpty())
            return fail(problem);
        if (cancelled())
            return {};
        auto sample = std::make_shared<Sample>();
        sample->file = file;
        sample->rate = reader->sampleRate;
        sample->data.setSize(int(reader->numChannels), int(reader->lengthInSamples));
        constexpr int block = 32768;
        double energy[2]{};
        // Content tag for accidental substitutions. Path and container metadata are excluded.
        uint64 tag = 14695981039346656037ULL;
        for (int i = 0; i < sample->size(); i += block) {
            int count = jmin(block, sample->size() - i);
            if (cancelled())
                return {};
            if (!reader->read(&sample->data, i, count, i, true, true))
                return fail("Decoding failed: " + file.getFileName());
            for (int c = 0; c < sample->data.getNumChannels(); c++) {
                auto *samples = sample->data.getWritePointer(c, i);
                for (int k = 0; k < count; k++) {
                    if (!std::isfinite(samples[k]))
                        samples[k] = 0;
                    uint32 bits = 0;
                    std::memcpy(&bits, samples + k, sizeof(bits));
                    tag = (tag ^ bits) * 1099511628211ULL;
                    energy[c] += double(samples[k]) * samples[k];
                }
            }
            progress = int(int64(i + count) * 30 / sample->size());
        }
        sample->audioId = String(sample->rate, 6) + "-" + String(sample->size()) + "-" +
                          String(sample->data.getNumChannels()) + "-" + String::toHexString(int64(tag));
        reader.reset();
        sample->analysisChannel = energy[1] > energy[0] ? 1 : 0;
        if (!sample->analyse(&job, begin, end, progress, &generation, token) || cancelled())
            return {};
        progress = 100;
        return sample;
    } catch (const std::bad_alloc &) {
        return fail("Insufficient memory for this sample");
    } catch (const std::exception &) {
        return fail("Could not read " + file.getFileName());
    }
}
