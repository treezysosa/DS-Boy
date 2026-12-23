// Message-thread state. Only write the six parameters that belong to a take.
struct Variations {
    static constexpr int ids[] = {5, 7, 10, 38, 24, 0};
    Values original{};
    std::array<Values, 12> takes{};
    int selected = -1;
    bool active = false;

    void generate(const Values &settings, Random &rng) {
        if (!active)
            original = settings;
        active = true;
        static constexpr int semitones[] = {-12, -7, -5, -3, -2, 0, 2, 3, 5, 7, 10, 12};
        static constexpr float rates[] = {.5f, .75f, 1.f, 1.25f, 1.5f, 2.f};
        for (int i = 0; i < 12; ++i) {
            auto &v = takes[i];
            v = original;
            v[5] = checkedValue(5, original[5] + semitones[i]);
            v[7] = checkedValue(7, original[7] * rates[rng.nextInt(6)]);
            v[10] = float(900 + rng.nextInt(17500));
            v[38] = rng.nextBool() ? 1.f : 0.f;
            v[24] = .001f + rng.nextFloat() * .058f;
            v[0] = .08f + rng.nextFloat() * .57f;
        }
        for (int i = 11; i > 0; --i)
            std::swap(takes[i], takes[rng.nextInt(i + 1)]);
        selected = -1;
    }
};
