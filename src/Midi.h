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
};
