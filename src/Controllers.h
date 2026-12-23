// One controller per sound dial. -1 means unassigned or no unconsumed event.
struct Controllers {
    std::atomic<int> number[N]{}, pending[N]{};
    std::atomic<int> learning{-1}, completed{-1};
    static bool dial(int id) { return (id >= 0 && id < 33) || id == delayMix; }

    Controllers() { reset(); }
    void reset() {
        learning = completed = -1;
        for (int i = 0; i < N; ++i) {
            number[i] = i == 10 ? 1 : -1;
            pending[i] = -1;
        }
    }
    void bind(int id, int cc) {
        if (!dial(id) || cc < -1 || cc >= 120)
            return;
        if (cc >= 0)
            for (auto &entry : number)
                if (entry.load() == cc)
                    entry = -1;
        number[id] = cc;
    }
    static float scaled(int i, int ccValue) {
        auto c = controls[i];
        float v = c.low + (c.high - c.low) * (float(ccValue) / 127.f);
        if (i == 13 || i == 15 || i == 16)
            v = std::round(v);
        return checkedValue(i, v);
    }
    void receive(int cc, int value, Values &settings) {
        if (cc < 0 || cc >= 120)
            return;
        int id = learning.exchange(-1);
        if (dial(id)) {
            bind(id, cc);
            completed = id;
        }
        for (int i = 0; i < N; ++i)
            if (number[i].load() == cc) {
                settings[i] = scaled(i, value);
                pending[i] = value;
                return;
            }
    }
    void overlay(Values &settings) const {
        for (int i = 0; i < N; ++i)
            if (int value = pending[i].load(); value >= 0)
                settings[i] = scaled(i, value);
    }
    void save(ValueTree tree) const {
        auto maps = tree.getOrCreateChildWithName("Controllers", nullptr);
        tree.setProperty("cc", number[10].load(), nullptr);
        for (int i = 0; i < N; ++i) {
            if (!dial(i))
                continue;
            maps.setProperty(controls[i].id, number[i].load(), nullptr);
            if (int v = pending[i].load(); v >= 0) {
                auto node = tree.getChildWithProperty("id", String(controls[i].id));
                if (node.isValid())
                    node.setProperty("value", scaled(i, v), nullptr);
            }
        }
    }
    void restore(const ValueTree &tree) {
        reset();
        auto maps = tree.getChildWithName("Controllers");
        if (!maps.isValid()) {
            bind(10, int(tree.getProperty("cc", 1)));
            return;
        }
        for (int i = 0; i < N; ++i)
            if (dial(i))
                bind(i, int(maps.getProperty(controls[i].id, -1)));
    }
};
