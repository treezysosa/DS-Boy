int checkInterface(Editor &editor, Processor &processor) {
    editor.timerCallback();
    VERIFY(editor.buttons.size() == 25 && editor.dials.size() == 34);
    for (auto size :
         {Point<int>(1080, 720), Point<int>(1260, 850), Point<int>(1680, 1050), Point<int>(2120, 1400)}) {
        editor.setSize(size.x, size.y);
        std::vector<Rect> occupied;
        for (auto *component : editor.getChildren()) {
            if (dynamic_cast<ResizableCornerComponent *>(component) != nullptr || !component->isVisible())
                continue;
            auto bounds = component->getBounds();
            VERIFY(!bounds.isEmpty() && editor.getLocalBounds().contains(bounds));
            for (auto r : occupied)
                VERIFY(!r.intersects(bounds));
            occupied.push_back(bounds);
        }
        for (int k = 60; k < 96; k++)
            VERIFY(editor.keyboard.contains(editor.keyRect(k)));
        auto snap = editor.createComponentSnapshot(editor.getLocalBounds(), true, 1.5f);
        VERIFY(snap.getWidth() == size.x * 3 / 2 && snap.getHeight() == size.y * 3 / 2);
    }
    auto &wave = editor.wave;
    wave.zoom = 16;
    wave.scroll = .25;
    wave.updateEnvelope(wave.getWidth());
    VERIFY(wave.frame(0) == processor.model.sample->size() / 4);
    VERIFY(wave.envelope.size() == size_t(wave.getWidth()));
    wave.zoom = 1;
    wave.scroll = 0;
    editor.action(3);
    VERIFY(wave.edit && editor.buttons[3]->getToggleState());
    editor.action(3);
    auto initial = processor.values();
    editor.dials[33]->setValue(.375, sendNotificationSync);
    VERIFY(std::abs(processor.values()[delayMix] - .375f) < .001f);
    processor.set(delayMix, initial[delayMix]);
    editor.dials[28]->setValue(.375, sendNotificationSync);
    VERIFY(std::abs(processor.values()[28] - .375f) < .001f);
    processor.set(28, initial[28]);
    VERIFY(std::abs(editor.dials[28]->getValue() - initial[28]) < .001);
    std::cout << "Interface bounds, 150% snapshots, waveform zoom and parameter binding passed"
              << std::endl;
    return 0;
}
