struct SkinButton final : Button {
    ThemeManager &theme;
    explicit SkinButton(ThemeManager &t) : Button("Color skins"), theme(t) {}
    void paintButton(Graphics &g, bool hover, bool down) override {
        auto r = getLocalBounds().reduced(1);
        auto &c = theme.current();
        box(g, r, hover || down ? panel : ink);
        g.setColour(c.primary.withAlpha(hover ? 1.f : .45f));
        g.drawRoundedRectangle(r.toFloat(), 5.f, 1.f);
        r.reduce(8, 0);
        for (int i = 0; i < 3; ++i)
            box(g, r.removeFromLeft(5).withSizeKeepingCentre(3, 13), c.accent(i), 1);
        label(g, r, c.name, c.primary, 13);
    }
};

struct SkinPicker final : Component {
    struct Tile final : Button {
        int index;
        explicit Tile(int i) : Button(ThemeManager::palettes[i].name), index(i) {}
        void paintButton(Graphics &g, bool hover, bool down) override {
            auto &c = ThemeManager::palettes[index];
            auto r = getLocalBounds().reduced(3);
            box(g, r, getToggleState() ? ink.interpolatedWith(c.primary, .16f) : ink, 6);
            g.setColour(c.primary.withAlpha(getToggleState() || hover || down ? 1.f : .3f));
            g.drawRoundedRectangle(r.toFloat(), 6, getToggleState() ? 2.f : 1.f);
            r.reduce(8, 7);
            auto stripe = r.removeFromTop(10);
            for (int i = 0; i < 3; ++i)
                box(g, stripe.removeFromLeft(stripe.getWidth() / (3 - i)).reduced(1, 0), c.accent(i), 2);
            label(g, r, c.name, getToggleState() ? c.primary : paper, 12);
        }
    };
    ThemeManager &theme;
    OwnedArray<Tile> tiles;
    TextButton randomise{"RANDOM COLOR ON STARTUP"}, reset{"DEFAULT"}, cancel{"CANCEL"}, apply{"SAVE"};
    int previous = 0, choice = 0;
    bool failed = false;
    explicit SkinPicker(ThemeManager &t) : theme(t) {
        setWantsKeyboardFocus(true);
        for (int i = 0; i < int(ThemeManager::palettes.size()); ++i) {
            auto *b = tiles.add(new Tile(i));
            addAndMakeVisible(b);
            b->onClick = [this, i] { preview(i); };
        }
        for (auto *b : {&randomise, &reset, &cancel, &apply})
            addAndMakeVisible(b);
        randomise.setClickingTogglesState(true);
        randomise.onClick = [this] {
            if (!randomise.getToggleState())
                preview(choice);
        };
        reset.onClick = [this] {
            randomise.setToggleState(false, dontSendNotification);
            preview(0);
        };
        cancel.onClick = [this] { dismiss(); };
        apply.getProperties().set("accent", 1);
        apply.setColour(TextButton::textColourOffId, ink);
        apply.onClick = [this] {
            if (theme.save(choice, randomise.getToggleState()))
                setVisible(false);
            else {
                failed = true;
                repaint();
            }
        };
    }
    void open() {
        if (isVisible())
            return;
        previous = theme.active;
        choice = theme.manual;
        failed = false;
        randomise.setToggleState(theme.randomStartup, dontSendNotification);
        mark();
        setVisible(true);
        toFront(false);
        if (isShowing())
            grabKeyboardFocus();
    }
    void mark() {
        for (auto *tile : tiles)
            tile->setToggleState(tile->index == theme.active, dontSendNotification);
        repaint();
    }
    void preview(int i) {
        choice = i;
        theme.preview(i);
        mark();
    }
    void dismiss() {
        if (!isVisible())
            return;
        theme.preview(previous);
        setVisible(false);
    }
    Rect card() const { return {(getWidth() - 760) / 2, 82, 760, 232}; }
    void resized() override {
        auto r = card().reduced(15);
        r.removeFromTop(30);
        for (int i = 0; i < 10; ++i)
            tiles[i]->setBounds(r.getX() + i % 5 * 146, r.getY() + i / 5 * 62, 146, 62);
        auto row = r.removeFromBottom(33);
        randomise.setBounds(row.removeFromLeft(254));
        apply.setBounds(row.removeFromRight(92));
        row.removeFromRight(8);
        cancel.setBounds(row.removeFromRight(92));
        row.removeFromRight(8);
        reset.setBounds(row.removeFromRight(92));
    }
    void paint(Graphics &g) override {
        auto r = card();
        box(g, r.expanded(5).translated(0, 4), Colours::black.withAlpha(.5f), 12);
        box(g, r, panel, 9);
        g.setColour(theme.current().primary);
        g.drawRoundedRectangle(r.toFloat(), 9, 1.5f);
        auto title = r.reduced(18, 10).removeFromTop(27);
        label(g, title.removeFromLeft(120), "COLOR SKINS", theme.current().primary, 16);
        label(g, title,
              failed ? "Unable to save appearance preferences"
                     : "Select a skin to preview both windows. Save to use it on startup.",
              failed ? Colours::orange : paper, 13);
    }
    void mouseDown(const MouseEvent &e) override {
        if (!card().contains(e.getPosition()))
            dismiss();
    }
    bool keyPressed(const KeyPress &k) override {
        if (k != KeyPress::escapeKey)
            return false;
        dismiss();
        return true;
    }
};
