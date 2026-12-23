// Desktop work areas and JUCE component bounds are both in logical pixels.
// Reserve room for the native title bar even when the taskbar is at the top.
struct LabPlacement {
    static Rect fit(Rect wanted, Rect area, bool centre) {
        auto safe = area.reduced(8).withTrimmedTop(36);
        if (safe.isEmpty())
            return wanted;
        int w = jmin(safe.getWidth(), jlimit(850, 2200, wanted.getWidth()));
        int h = jmin(safe.getHeight(), jlimit(500, 1500, wanted.getHeight()));
        if (centre || !area.intersects(wanted))
            return safe.withSizeKeepingCentre(w, h);
        return {jlimit(safe.getX(), safe.getRight() - w, wanted.getX()),
                jlimit(safe.getY(), safe.getBottom() - h, wanted.getY()), w, h};
    }
    static Rect restore(const ValueTree &state, Rect owner, bool centre) {
        Rect wanted = Rect::fromString(state["labBounds"].toString());
        if (wanted.isEmpty()) {
            wanted = {0, 0, 1050, 700};
            centre = true;
        }
        auto &screens = Desktop::getInstance().getDisplays();
        auto *monitor = screens.getDisplayForRect(wanted);
        if (centre || !monitor || !monitor->userArea.intersects(wanted)) {
            centre = true;
            monitor = screens.getDisplayForRect(owner);
        }
        if (!monitor)
            monitor = screens.getPrimaryDisplay();
        return monitor ? fit(wanted, monitor->userArea, centre) : Rect(40, 60, 1050, 700);
    }
};

struct LabWindow final : DocumentWindow {
    std::function<void()> dismiss;
    LabWindow() : DocumentWindow("DS BOY   /   NOTE LAB", ink, closeButton | minimiseButton) {
        setUsingNativeTitleBar(true);
        setResizable(true, true);
        setResizeLimits(850, 500, 2200, 1500);
    }
    void closeButtonPressed() override {
        if (dismiss)
            dismiss();
    }
};

// One panel per processor. Neither the host editor nor the floating peer owns it.
struct LabWorkspace final : Component, private ComponentListener, private Timer {
    Processor &processor;
    Skin skin{processor.theme, *this};
    Lab lab;
    TextButton switchView{"DOCK"}, back{"SAMPLER"};
    Component::SafePointer<Component> host;
    std::unique_ptr<LabWindow> window;
    bool docked = false;
    int version = -1, ticks = 0;
    explicit LabWorkspace(Processor &p) : processor(p), lab(p) {
        setLookAndFeel(&skin);
        setOpaque(true);
        addAndMakeVisible(lab);
        addAndMakeVisible(switchView);
        addAndMakeVisible(back);
        switchView.onClick = [this] { open(!docked); };
        back.onClick = [this] { close(); };
        lab.active(false);
    }
    ~LabWorkspace() override {
        stopTimer();
        if (window) {
            window->removeComponentListener(this);
            window->dismiss = nullptr;
        }
        detach();
        window.reset();
        setLookAndFeel(nullptr);
    }
    void attach(Component &editor) {
        host = &editor;
        switchView.setEnabled(true);
    }
    void release(Component &editor) {
        if (host.getComponent() != &editor)
            return;
        if (docked)
            close();
        host = nullptr;
        switchView.setEnabled(false);
    }
    Rect anchor() const { return host ? host->getScreenBounds() : Rect(); }
    void detach() {
        setVisible(false);
        if (window) {
            window->setVisible(false);
            window->clearContentComponent();
        }
        if (auto *parent = getParentComponent())
            parent->removeChildComponent(this);
    }
    void close() {
        stopTimer();
        lab.active(false);
        detach();
        docked = false;
    }
    void saveBounds() {
        if (window && window->isVisible() && !window->isMinimised() && !docked &&
            version == processor.restoredVersion)
            processor.params.state.setProperty("labBounds", window->getBounds().toString(), nullptr);
    }
    void componentMovedOrResized(Component &, bool, bool) override { saveBounds(); }
    void open(bool embed, bool centre = false) {
        if (embed && !host)
            return;
        version = processor.restoredVersion;
        if (!embed && !window) {
            window = std::make_unique<LabWindow>();
            window->dismiss = [this] { close(); };
            window->addComponentListener(this);
        }
        if (!embed && !window->getPeer() && host)
            embed = true;
        detach();
        docked = embed;
        processor.params.state.setProperty("labDocked", docked, nullptr);
        if (docked) {
            host->addAndMakeVisible(this);
            fitEditor();
            toFront(false);
        } else {
            if (window->isMinimised())
                window->setMinimised(false);
            window->setContentNonOwned(this, false);
            window->setBounds(LabPlacement::restore(processor.params.state, anchor(), centre));
            window->setVisible(true);
            window->toFront(true);
            saveBounds();
        }
        switchView.setButtonText(docked ? "FLOAT" : "DOCK");
        switchView.setEnabled(host != nullptr);
        back.setVisible(docked);
        lab.active(true);
        startTimerHz(20);
    }
    void fitEditor() {
        if (docked && host)
            setBounds(host->getLocalBounds().withTrimmedBottom(16));
    }
    void timerCallback() override {
        if (version != processor.restoredVersion) {
            open(host && bool(processor.params.state.getProperty("labDocked", false)));
            return;
        }
        // Recover an inaccessible title bar after monitor removal.
        if (++ticks >= 20 && !docked && window && !window->isMinimised()) {
            ticks = 0;
            const auto bounds = window->getBounds();
            const auto &screens = Desktop::getInstance().getDisplays();
            auto *screen = screens.getDisplayForRect(bounds);
            if (screen && !screen->userArea.intersects(bounds.withHeight(32)))
                window->setBounds(LabPlacement::restore(processor.params.state, anchor(), true));
        }
        repaint(0, 0, getWidth(), 44);
    }
    void resized() override {
        auto r = getLocalBounds();
        auto header = r.removeFromTop(44).reduced(10, 7);
        switchView.setBounds(header.removeFromRight(78));
        back.setBounds(header.removeFromRight(100).reduced(4, 0));
        lab.setBounds(r);
    }
    void paint(Graphics &g) override {
        g.fillAll(ink);
        auto r = getLocalBounds().removeFromTop(44);
        box(g, r, panel, 0);
        r = r.reduced(10, 6);
        label(g, r.removeFromLeft(115), "NOTE LAB", processor.theme.current().primary, 19);
        r.removeFromRight(docked ? 182 : 86);
        auto &p = processor;
        label(g, r.removeFromRight(196),
              String(p.model.tempo, 1) + " BPM   /   " + (p.hasHostTempo ? "DAW " : "ALT ") +
                  String(p.tempo.load(), 1),
              paper, 13);
        auto s = p.model.sample;
        label(g, r.removeFromLeft(jmin(230, r.getWidth() / 2)), s ? s->file.getFileName() : "NO SAMPLE",
              paper, 13);
        r = r.reduced(6, 2);
        if (!s || s->peaks.empty() || r.isEmpty())
            return;
        g.setColour(processor.theme.current().secondary);
        for (int i = 0; i < r.getWidth(); ++i) {
            const auto peak = s->peaks[size_t(i) * s->peaks.size() / size_t(r.getWidth())];
            const auto height = jlimit(1, r.getHeight(), int(jmin(1.f, peak) * r.getHeight()));
            g.fillRect(r.getX() + i, r.getCentreY() - height / 2, 1, height);
        }
        auto pos = p.playing ? p.labTime.load() / s->duration() : double(p.head.load());
        g.setColour(processor.theme.current().primary);
        g.fillRect(r.getX() + int(jlimit(0., 1., pos) * (r.getWidth() - 1)), r.getY(), 2, r.getHeight());
    }
};

void Processor::releaseWorkspace() {
    if (!workspace)
        return;
    if (auto *manager = MessageManager::getInstanceWithoutCreating();
        manager && !manager->currentThreadHasLockedMessageManager()) {
        const MessageManagerLock lockUI;
        workspace.reset();
    } else
        workspace.reset();
}
