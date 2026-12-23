const Colour ink(0xff10141e), panel(0xff252c39), mint(0xff56f5cf), violet(0xffb39aff), paper(0xffe1e9f5),
    muted(0xff98aac3);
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
    void choose(Component *owner, String title, String pattern, bool save, std::function<void(File)> fn) {
        chooser = std::make_unique<FileChooser>(title, File(), pattern);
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
struct Skin : LookAndFeel_V4 {
    Skin() {
        setColour(TextButton::buttonColourId, panel);
        setColour(TextButton::buttonOnColourId, mint);
        setColour(TextButton::textColourOnId, ink);
        setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
        setColour(ComboBox::backgroundColourId, ink);
        setColour(ComboBox::outlineColourId, panel);
    }
    void drawRotarySlider(Graphics &g, int x, int y, int w, int h, float v, float a, float b,
                          Slider &) override {
        auto r = Rect(x, y, w, h).toFloat().reduced(4);
        auto centre = r.getCentre();
        float rad = jmin(r.getWidth(), r.getHeight()) * .5f;
        g.setGradientFill(ColourGradient(Colour(0xff657187), 0, r.getY(), ink, 0, r.getBottom(), false));
        g.fillEllipse(centre.x - rad, centre.y - rad, 2 * rad, 2 * rad);
        Path arc;
        arc.addCentredArc(centre.x, centre.y, rad, rad, 0, a, a + (b - a) * v, true);
        g.setColour(mint);
        g.strokePath(arc, PathStrokeType(2.4f));
        g.drawLine({centre.getPointOnCircumference(rad * .5f, a + (b - a) * v),
                    centre.getPointOnCircumference(rad * .85f, a + (b - a) * v)},
                   2);
    }
};
