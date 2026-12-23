constexpr const char *effects[] = {"REV", "G4",   "G8",    "G16", "R4",  "R8",  "R16", "HALF",
                                   "2X",  "STOP", "GRAIN", "SWP", "DUB", "ATK", "REL"};
int mapping(int key) {
    if (key < 60 || key >= 96)
        return 0;
    static constexpr int map[] = {1, -1, 2, -2, 3, 4, -3, 5, -4, 6, -5, 7};
    int n = map[key % 12], oct = (key - 60) / 12;
    return n > 0 ? n + 7 * oct : n - 5 * oct;
}
struct Event {
    int key;
    float velocity;
    int slice = -1;
    int source = 0;
};

// Each source owns its own momentary hold. MIDI uses 1..16, the editor uses 0.
struct PerformanceKeys {
    unsigned held[15]{};
    bool latch = false;
    void configure(bool full, bool nextLatch, int &mask) {
        if (full || latch != nextLatch) {
            for (auto &h : held)
                h = 0;
            mask = 0;
        }
        latch = nextLatch;
    }
    void press(int index, int source, bool down, int &mask) {
        const unsigned owner = 1u << source;
        auto &owners = held[index];
        if (down)
            owners |= owner;
        else
            owners &= ~owner;
        const int bit = 1 << index;
        if (latch) {
            if (down)
                mask ^= bit;
        } else if (owners)
            mask |= bit;
        else
            mask &= ~bit;
    }
};
constexpr int variationSource = 17;
