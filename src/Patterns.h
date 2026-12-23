// Scale degrees are relative to the selected tonic. One chord per beat.
inline std::vector<Note> phrase(int kind, int tonic, double start, double beat, double end) {
    std::vector<Note> out;
    auto add = [&](int key, double at, double length, int velocity) {
        const auto time = start + at * beat;
        if (time + .01 <= end && key >= 24 && key <= 119)
            out.push_back({key, time, jmin(length * beat, end - time), velocity});
    };
    if (kind <= 3) {
        add(tonic, 0, 1, 104);
        add(tonic + (kind == 2 ? 3 : 4), 0, 1, 92);
        add(tonic + 7, 0, 1, 90);
        if (kind == 3)
            add(tonic + 11, 0, 1, 82);
    } else if (kind == 4) {
        const int roots[] = {0, 7, 9, 5};
        for (int i = 0; i < 4; ++i)
            for (int offset : {0, i == 2 ? 3 : 4, 7})
                add(tonic + roots[i] + offset, i, .94, offset == 0 ? 104 : 84);
    } else if (kind == 5) {
        const int melody[] = {0, 3, 5, 7, 10, 7, 5, 3};
        for (int i = 0; i < 8; ++i)
            add(tonic + melody[i], i * .5, .44, i % 2 ? 82 : 108);
    } else {
        const int bass[] = {0, 7, 9, 5};
        int root = 36 + tonic % 12;
        for (int i = 0; i < 4; ++i) {
            add(root + bass[i], i, .62, 110);
            add(root + bass[i] + 12, i + .75, .18, 76);
        }
    }
    return out;
}
