const Colour ink(0xff10141e), panel(0xff252c39), paper(0xffe1e9f5), muted(0xff98aac3);
using Rect = Rectangle<int>;
void box(Graphics &g, Rect r, Colour c, float radius = 5) {
    g.setColour(c);
    g.fillRoundedRectangle(r.toFloat(), radius);
}
void label(Graphics &g, Rect r, String str, Colour c = paper, float size = 13) {
    g.setColour(c);
    g.setFont(Font(FontOptions(size, Font::bold)));
    g.drawFittedText(str, r, Justification::centred, 1, .7f);
}
struct Surface {
    Processor &p;
    std::unique_ptr<FileChooser> chooser;
    explicit Surface(Processor &proc) : p(proc) {}
    void choose(Component *owner, String title, String pattern, bool save, std::function<void(File)> fn,
                File initial = {}) {
        chooser = std::make_unique<FileChooser>(title, initial, pattern);
        chooser->launchAsync(
            (save ? FileBrowserComponent::saveMode | FileBrowserComponent::warnAboutOverwriting
                  : FileBrowserComponent::openMode) |
                FileBrowserComponent::canSelectFiles,
            [safe = Component::SafePointer<Component>(owner), fn](auto &c) {
                auto f = c.getResult();
                if (safe && f != File())
                    fn(f);
            });
    }
    void menu(Component *owner, StringArray items, std::function<void(int)> fn) {
        PopupMenu m;
        int i = 0;
        for (auto item : items)
            m.addItem(++i, item);
        m.showMenuAsync(PopupMenu::Options().withParentComponent(nullptr),
                        [safe = Component::SafePointer<Component>(owner), fn](int n) {
                            if (safe && n)
                                fn(n);
                        });
    }
};
struct Skin : LookAndFeel_V4, private ChangeListener {
    ThemeManager &theme;
    Component &root;
    Skin(ThemeManager &manager, Component &view) : theme(manager), root(view) {
        theme.addChangeListener(this);
        update();
    }
    ~Skin() override { theme.removeChangeListener(this); }
    void changeListenerCallback(ChangeBroadcaster *) override {
        update();
        root.repaint();
    }
    void update() {
        setColour(TextButton::buttonColourId, panel);
        setColour(TextButton::buttonOnColourId, theme.current().primary);
        setColour(TextButton::textColourOnId, ink);
        setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
        setColour(ComboBox::backgroundColourId, ink);
        setColour(ComboBox::outlineColourId, theme.current().secondary.withAlpha(.32f));
        setColour(ComboBox::arrowColourId, theme.current().primary);
        setColour(Slider::thumbColourId, theme.current().primary);
    }
    void drawButtonText(Graphics &g, TextButton &button, bool hover, bool down) override {
        int transport = int(button.getProperties().getWithDefault("transport", 0));
        if (transport) {
            auto mid = button.getLocalBounds().toFloat().getCentre();
            float x = mid.x, y = mid.y;
            g.setColour(button.getToggleState() ? ink : paper.withAlpha(button.isEnabled() ? 1.f : .42f));
            if (transport == 2) {
                Path triangle;
                triangle.addTriangle(x - 7, y - 11, x + 10, y, x - 7, y + 11);
                g.fillPath(triangle);
            } else if (transport == 3) {
                g.fillRoundedRectangle(x - 8, y - 8, 16, 16, 2);
            } else if (transport == 32) {
                g.setColour(button.getToggleState() ? ink : Colours::salmon);
                g.fillEllipse(x - 9, y - 9, 18, 18);
            } else {
                Path loop;
                loop.startNewSubPath(x, y);
                loop.cubicTo(x + 22, y - 29, x + 22, y + 29, x, y);
                loop.cubicTo(x - 22, y - 29, x - 22, y + 29, x, y);
                g.strokePath(loop, PathStrokeType(2.5f));
            }
            return;
        }
        auto text = button.getButtonText();
        if (text != "+" && text != "-") {
            LookAndFeel_V4::drawButtonText(g, button, hover, down);
            return;
        }
        auto centre = button.getLocalBounds().getCentre();
        g.setColour(down ? theme.current().primary : paper);
        g.fillRect(centre.x - 4, centre.y - 1, 8, 2);
        if (text == "+")
            g.fillRect(centre.x - 1, centre.y - 4, 2, 8);
    }
    void drawButtonBackground(Graphics &g, Button &b, const Colour &background, bool hover,
                              bool down) override {
        auto r = b.getLocalBounds().toFloat().reduced(1);
        bool lit = b.getToggleState();
        const int role = int(b.getProperties().getWithDefault("accent", 0));
        auto c = lit ? theme.current().primary : role ? theme.current().accent(role - 1) : background;
        if (hover)
            c = c.brighter(.12f);
        g.setColour(ink);
        g.fillRoundedRectangle(r.translated(0, 1), 6);
        g.setGradientFill(
            ColourGradient(c.brighter(.08f), 0, 0, c.darker(down ? .45f : .14f), 0, r.getHeight(), false));
        g.fillRoundedRectangle(r, 5);
        g.setColour(hover || b.hasKeyboardFocus(false) ? theme.current().primary
                    : lit                              ? paper
                                                       : theme.current().secondary.withAlpha(.32f));
        g.drawRoundedRectangle(r, 5, 1);
    }
    void drawLinearSlider(Graphics &g, int x, int y, int w, int h, float pos, float, float,
                          Slider::SliderStyle, Slider &) override {
        int mid = x + w / 2;
        box(g, {mid - 4, y, 8, h}, ink, 3);
        box(g, {mid - 2, int(pos), 4, jmax(0, y + h - int(pos))}, theme.current().primary, 2);
        for (int i = 0; i <= 8; i++) {
            g.setColour(muted.withAlpha(.6f));
            g.fillRect(mid - 14, y + h * i / 8, i % 4 == 0 ? 8 : 4, 1);
        }
        box(g, {mid - 11, int(pos) - 5, 22, 12}, ink, 3);
        box(g, {mid - 10, int(pos) - 5, 20, 10}, paper, 2);
        box(g, {mid - 9, int(pos) - 1, 18, 2}, panel, 0);
    }
    void drawRotarySlider(Graphics &g, int x, int y, int w, int h, float v, float a, float b,
                          Slider &slider) override {
        const auto dial = theme.current().accent(int(slider.getProperties().getWithDefault("accent", 0)));
        auto r = Rect(x, y, w, h).toFloat().reduced(4);
        auto centre = r.getCentre();
        float rad = jmin(34.f, jmin(r.getWidth(), r.getHeight()) * .5f);
        if (rad < 4)
            return;
        auto ring = [&](float end, Colour c, float thickness) {
            Path arc;
            arc.addCentredArc(centre.x, centre.y, rad, rad, 0, a, end, true);
            g.setColour(c);
            g.strokePath(arc, PathStrokeType(thickness, PathStrokeType::curved, PathStrokeType::rounded));
        };
        float angle = a + (b - a) * v;
        ring(b, ink, 3);
        ring(angle, dial.withAlpha(.16f), 6);
        ring(angle, dial, 2);
        auto face = Rectangle<float>(2 * rad - 6, 2 * rad - 6).withCentre(centre);
        g.setColour(ink);
        g.fillEllipse(face.translated(0, 2));
        g.setGradientFill(
            ColourGradient(Colour(0xff617086), 0, face.getY(), ink, 0, face.getBottom(), false));
        g.fillEllipse(face);
        g.setColour(muted.withAlpha(.45f));
        g.drawEllipse(face, .8f);
        g.setColour(paper);
        g.drawLine({centre.getPointOnCircumference(rad * .34f, angle),
                    centre.getPointOnCircumference(rad * .78f, angle)},
                   2);
    }
};
