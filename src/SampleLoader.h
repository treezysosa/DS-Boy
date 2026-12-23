#pragma once
// Worker-only decode. A replaced job drops its private buffer and progress
// counter without touching the editable project or the audio reader.
inline std::shared_ptr<Sample> loadSample(const File &file, ThreadPoolJob &job, int begin, int end,
                                          std::atomic<int> &progress, std::atomic<int> &generation,
                                          int token) {
    auto cancelled = [&] { return generation.load() != token || job.shouldExit(); };
    if (cancelled() || !file.existsAsFile())
        return {};
    AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<AudioFormatReader> reader(formats.createReaderFor(file));
    if (!reader || reader->lengthInSamples <= 0 || reader->lengthInSamples > 60000000 ||
        reader->numChannels < 1 || reader->numChannels > 2 || !std::isfinite(reader->sampleRate) ||
        reader->sampleRate < 8000 || reader->sampleRate > 384000 || cancelled())
        return {};
    auto sample = std::make_shared<Sample>();
    sample->file = file;
    sample->rate = reader->sampleRate;
    sample->data.setSize(int(reader->numChannels), int(reader->lengthInSamples));
    constexpr int block = 32768;
    for (int i = 0; i < sample->size(); i += block) {
        int count = jmin(block, sample->size() - i);
        if (cancelled() || !reader->read(&sample->data, i, count, i, true, true))
            return {};
        for (int c = 0; c < sample->data.getNumChannels(); c++) {
            auto *samples = sample->data.getWritePointer(c, i);
            for (int k = 0; k < count; k++)
                if (!std::isfinite(samples[k]))
                    samples[k] = 0;
        }
    }
    if (!sample->analyse(&job, begin, end, progress, &generation, token) || cancelled())
        return {};
    return sample;
}
