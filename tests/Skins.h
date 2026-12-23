int checkSkins(Processor &p, Editor &editor, Lab &lab) {
    auto &theme = p.theme;
    auto &picker = editor.picker;
    const auto original = p.values();
    const auto source = p.model.sample;
    const auto notes = encode(p.model);
    const auto pixel = source->spectrum.getPixelAt(5, 50);
    auto layout = [](Component &root) {
        std::vector<Rect> bounds;
        for (auto *child : root.getChildren())
            bounds.push_back(child->getBounds());
        return bounds;
    };
    const auto mainLayout = layout(editor), labLayout = layout(lab);
    auto image = [](Component &root) { return root.createComponentSnapshot(root.getLocalBounds()); };
    auto write = [](Image bitmap, String name) {
        auto file = File::getCurrentWorkingDirectory().getChildFile(name + ".png");
        FileOutputStream stream(file);
        return stream.openedOk() && PNGImageFormat().writeImageToStream(bitmap, stream);
    };
    auto folder = File::getCurrentWorkingDirectory().getChildFile("Skins");
    VERIFY(folder.createDirectory().wasOk());
    Image gallery(Image::RGB, 1280, 2350, true);
    auto canvas = std::make_unique<Graphics>(gallery);
    auto &sheet = *canvas;
    sheet.fillAll(ink);
    auto &manager = p.theme;
    TemporaryFile prefs(".xml");
    Processor control(prefs.getFile());
    control.model = p.model;
    control.publish();
    control.prepareToPlay(48000, 256);
    p.prepareToPlay(48000, 256);
    MemoryBlock before, after;
    p.getStateInformation(before);
    std::vector<uint32> tones;
    for (int i = 0; i < 10; ++i) {
        manager.preview(i);
        VERIFY(theme.active == i && control.theme.active == 0);
        VERIFY(layout(editor) == mainLayout && layout(lab) == labLayout);
        VERIFY(p.values() == original && source == p.model.sample && encode(p.model) == notes);
        auto main = image(editor), roll = image(lab);
        VERIFY(lab.renderedTheme == i && source->spectrum.getPixelAt(5, 50) == pixel);
        auto tone = lab.display.getPixelAt(5, 50).getARGB();
        VERIFY(std::find(tones.begin(), tones.end(), tone) == tones.end());
        tones.push_back(tone);
        const String name = theme.current().name;
        VERIFY(write(main, "Skins/" + name));
        VERIFY(write(roll, "Skins/" + name + " - Note Lab"));
        int x = (i % 2) * 640, y = (i / 2) * 470;
        label(sheet, {x, y, 640, 38}, name, theme.current().primary, 20);
        sheet.drawImage(main, x + 8, y + 38, 624, 421, 0, 0, main.getWidth(), main.getHeight());
        AudioBuffer<float> a(2, 256), b(2, 256);
        MidiBuffer ma, mb;
        if (!i) {
            ma.addEvent(MidiMessage::noteOn(1, 60, 1.f), 0);
            mb.addEvent(MidiMessage::noteOn(1, 60, 1.f), 0);
        }
        p.processBlock(a, ma);
        control.processBlock(b, mb);
        VERIFY(a.getMagnitude(0, 256) > .01f);
        for (int c = 0; c < 2; ++c)
            for (int n = 0; n < 256; ++n)
                VERIFY(a.getSample(c, n) == b.getSample(c, n));
    }
    canvas.reset();
    for (int i = 0; i < 10; ++i) {
        int x = (i % 2) * 640, y = (i / 2) * 470;
        VERIFY(gallery.getPixelAt(x + 320, y + 200) != gallery.getPixelAt(x, y));
    }
    p.getStateInformation(after);
    VERIFY(before == after && write(gallery, "Skins"));
    theme.preview(0);
    picker.open();
    picker.tiles[5]->onClick();
    VERIFY(theme.active == 5 && theme.manual == 0);
    VERIFY(write(image(editor), "SkinPicker"));
    picker.cancel.onClick();
    VERIFY(theme.active == 0 && !picker.isVisible());
    picker.open();
    picker.tiles[7]->onClick();
    picker.apply.onClick();
    VERIFY(theme.manual == 7 && !picker.isVisible());
    ThemeManager manual(theme.file);
    VERIFY(manual.active == 7 && !manual.randomStartup);
    picker.open();
    picker.randomise.setToggleState(true, dontSendNotification);
    picker.apply.onClick();
    int last = 7;
    for (int i = 0; i < 16; ++i) {
        ThemeManager fresh(theme.file);
        VERIFY(fresh.randomStartup && fresh.manual == 7 && fresh.active != last &&
               ThemeManager::valid(fresh.active));
        last = fresh.active;
    }
    Processor instance(theme.file);
    const auto random = instance.theme.active;
    for (int i = 0; i < 2; ++i) {
        Editor reopened(instance);
        reopened.showLab(true);
        VERIFY(instance.theme.active == random && &instance.workspace->lab.skin.theme == &instance.theme);
        instance.workspace->close();
    }
    VERIFY(instance.theme.save(instance.theme.manual, false));
    ThemeManager restored(theme.file);
    VERIFY(restored.active == 7 && !restored.randomStartup);
    picker.open();
    picker.reset.onClick();
    picker.apply.onClick();
    VERIFY(theme.active == 0 && theme.manual == 0 && !theme.randomStartup);
    std::cout << "Ten skin snapshots, geometry, identical audio, state isolation, preview, startup and "
                 "recall passed\n";
    return 0;
}
