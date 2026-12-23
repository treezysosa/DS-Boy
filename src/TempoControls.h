// Included in Editor alongside the other UI actions.
TapTempo taps;
TextButton tapButton{"TAP"};
void setGridTempo(double value) {
    if (value < 15 || value > 600 || !std::isfinite(value)) {
        p.status = "Tempo outside 15 - 600 BPM";
        return;
    }
    sampleTempo.setValue(value, sendNotificationSync);
}
void tapAt(double time) {
    auto value = taps.tap(time);
    if (value > 0)
        setGridTempo(value);
    p.status = value > 0 ? "Tapped   " + String(sampleTempo.getValue(), 1) + " BPM"
                         : String("Tap again on the next beat");
}
void setFirstBeat(double time) {
    if (!p.model.sample)
        return;
    p.model.offset = jlimit(0., p.model.sample->duration() - 1. / p.model.sample->rate, time);
    p.publish();
    p.status = "Grid start   " + String(p.model.offset, 3) + " s";
}
void fitBars() {
    if (auto sample = p.model.sample) {
        double length = sample->duration() - p.model.offset;
        if (length > 0)
            setGridTempo(60. * bars.getValue() * beats / length);
    }
}
void tempoAction(int id) {
    auto &m = p.model;
    if (!m.sample)
        return;
    auto &s = *m.sample;
    int k = jlimit(0, int(m.cuts.size()) - 2, wave.selected);
    switch (id) {
    case 1:
    case 2:
    case 3:
        if (p.estimate.bpm > 0)
            setGridTempo(p.estimate.alternative(id - 2));
        break;
    case 4:
        if (p.estimate.bpm > 0)
            setFirstBeat(p.estimate.firstBeat);
        break;
    case 5:
        setFirstBeat(m.cuts[k] / s.rate);
        break;
    case 6:
        setFirstBeat(0);
        break;
    case 7:
    case 8:
        setFirstBeat(m.offset + (id == 7 ? -.01 : .01));
        break;
    case 9:
    case 10:
        beats = id == 9 ? 3 : 4;
        storeUI();
        break;
    case 11:
        fitBars();
        break;
    case 12:
        p.findTempo(m.cuts[k], m.cuts[k + 1]);
        break;
    case 13:
        wave.clearRegion();
        p.findTempo();
        break;
    case 14:
        if (wave.hasRegion())
            p.findTempo(wave.regionFirst, wave.regionEnd);
        break;
    case 15:
        if (wave.hasRegion())
            setFirstBeat(wave.regionFirst / s.rate);
        break;
    case 16:
        wave.clearRegion();
        break;
    }
}
void tempoMenu() {
    auto sample = p.model.sample;
    if (!sample)
        return;
    const auto result = p.estimate;
    PopupMenu main, align;
    main.addSectionHeader(p.tempoMessage());
    if (result.bpm > 0) {
        for (int id : {2, 1, 3}) {
            double value = result.alternative(id - 2);
            main.addItem(id,
                         String(id == 2   ? "Accept"
                                : id == 1 ? "Half"
                                          : "Double") +
                             "   " + String(value, 1) + " BPM",
                         value >= 15 && value <= 600);
        }
        align.addItem(4, "Detected beat   " + String(result.firstBeat, 3) + " s");
    }
    align.addItem(5, "Selected slice start");
    align.addItem(15, "Range start", wave.hasRegion());
    align.addItem(6, "File start");
    align.addItem(7, "Earlier by 10 ms");
    align.addItem(8, "Later by 10 ms");
    main.addSubMenu("First beat   " + String(p.model.offset, 3) + " s", align);
    main.addSectionHeader(result.meter ? "Possible meter   " + String(result.meter) + "/4"
                                       : String("Meter and length"));
    main.addItem(9, "3/4", true, beats == 3);
    main.addItem(10, "4/4", true, beats == 4);
    main.addItem(11, "Fit " + String(int(bars.getValue())) + " bars from first beat to end");
    main.addSeparator();
    main.addItem(12, "Analyze selected slice", p.progress < 0);
    main.addItem(13, "Analyze entire sample", p.progress < 0);
    main.addItem(14, "Analyze range (Alt-drag)", wave.hasRegion() && p.progress < 0);
    main.addItem(16, "Clear range", wave.hasRegion());
    main.showMenuAsync(PopupMenu::Options().withTargetComponent(buttons[23]),
                       [safe = Component::SafePointer<Editor>(this), sample](int id) {
                           if (safe && id && safe->p.model.sample == sample)
                               safe->tempoAction(id);
                       });
}
