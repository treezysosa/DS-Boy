struct Control {
    const char *id;
    float low, high, init;
};
constexpr Control controls[] = {{"Saturation", 0, 1, 0},
                                {"Drive", 1, 12, 2},
                                {"Character", 0, 1, 0},
                                {"Noise", 0, .05f, 0},
                                {"Texture", 0, 1, 1},
                                {"Pitch", -24, 24, 0},
                                {"Fine", -100, 100, 0},
                                {"Speed", .25, 3, 1},
                                {"Start", 0, .99f, 0},
                                {"End", .01f, 1, 1},
                                {"Cutoff", 30, 20000, 20000},
                                {"Resonance", .5, 8, .707f},
                                {"Motion", 0, 1, 0},
                                {"Type", 0, 2, 0},
                                {"FilterMix", 0, 1, 1},
                                {"Bits", 2, 16, 12},
                                {"Hold", 1, 64, 1},
                                {"Amount", 0, 1, 0},
                                {"CrushMix", 0, 1, 0},
                                {"Time", .01f, 2, .3f},
                                {"Feedback", 0, .94f, .35f},
                                {"Echo", 0, 1, 0},
                                {"Stereo", 0, 1, 0},
                                {"Beats", 0, 4, 0},
                                {"Attack", 0, 2, .002f},
                                {"Decay", .001f, 3, .25f},
                                {"Sustain", 0, 1, 1},
                                {"Release", .002f, 5, .15f},
                                {"Volume", 0, 1, .8f},
                                {"Gain", -24, 12, 0},
                                {"Pan", -1, 1, 0},
                                {"Master", 0, 1, 1},
                                {"Fade", .001f, .05f, .003f},
                                {"Full", 0, 1, 0},
                                {"Sync", 0, 1, 0},
                                {"Loop", 0, 1, 0},
                                {"Triplet", 0, 1, 0},
                                {"Clean", 0, 1, 0},
                                {"Reverse", 0, 1, 0},
                                {"Gate", 0, 1, 0},
                                {"Latch", 0, 1, 0},
                                {"Voices", 1, 32, 8},
                                {"Fallback", 30, 300, 120},
                                {"Mix", 0, 1, .5f}};
constexpr int delayMix = 43;
float checkedValue(int i, float value) {
    const auto &c = controls[i];
    return std::isfinite(value) ? jlimit(c.low, c.high, value) : c.init;
}
constexpr int N = int(std::size(controls));
using Values = std::array<float, N>;
AudioProcessorValueTreeState::ParameterLayout layout() {
    AudioProcessorValueTreeState::ParameterLayout list;
    for (int i = 0; i < N; i++) {
        auto c = controls[i];
        list.add(std::make_unique<AudioParameterFloat>(
            ParameterID{c.id, 1}, c.id,
            NormalisableRange<float>(
                c.low, c.high, ((i >= 33 && i < delayMix) || i == 13 || i == 15 || i == 16) ? 1.f : 0.f),
            c.init));
    }
    return list;
}
