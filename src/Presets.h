void presets() {
    menu(this,
         {"Factory / Default", "Factory / Dust", "Factory / Wide Dub", "Save project preset",
          "Open project preset"},
         [this](int n) {
             if (n <= 3) {
                 p.variations = {};
                 p.send({60, 0, -1, variationSource});
                 for (int i = 0; i < N; i++)
                     p.set(i, controls[i].init);
                 if (n == 2) {
                     p.set(0, .55);
                     p.set(15, 8);
                     p.set(16, 4);
                     p.set(17, 1);
                     p.set(18, .7);
                 }
                 if (n == 3) {
                     p.set(21, .45);
                     p.set(22, 1);
                     p.set(23, .75);
                     p.set(20, .65);
                 }
                 return;
             }
             choose(this, "DS BOY project", "*.dsboy", n == 4, [this, n](File f) {
                 MemoryBlock b;
                 if (n == 4) {
                     p.getStateInformation(b);
                     p.status = f.withFileExtension("dsboy").replaceWithData(b.getData(), b.getSize())
                                    ? "Saved"
                                    : "Save failed";
                 } else if (f.loadFileAsData(b))
                     p.setStateInformation(b.getData(), int(b.getSize()));
             });
         });
}
void chooseTake(int action) {
    auto &bank = p.variations;
    if (!bank.active || !p.model.sample)
        return;
    if (action == 13) {
        bank = {};
        p.status = "Take kept";
        return;
    }
    if (action == 14) {
        bank.generate(p.values(), Random::getSystemRandom());
        action = 1;
    }
    const bool restore = action == 15;
    const auto &settings = restore ? bank.original : bank.takes[action - 1];
    for (int id : Variations::ids)
        p.set(id, settings[id]);
    if (restore) {
        bank = {};
        p.send({60, 0, -1, variationSource});
        p.status = "Original restored";
        return;
    }
    bank.selected = action - 1;
    p.status = "Take " + String(action) + " / 12";
    const int slice = p.values()[33] > .5f ? -2 : jlimit(0, int(p.model.cuts.size()) - 2, wave.selected);
    p.send({60, 1, slice, variationSource});
}
void randomise() {
    auto &bank = p.variations;
    if (!bank.active || bank.selected < 0)
        bank.generate(p.values(), Random::getSystemRandom());
    StringArray choices;
    for (int i = 0; i < 12; ++i) {
        auto &take = bank.takes[i];
        choices.add(String(i == bank.selected ? "* " : "") + "Take " + String(i + 1) + "    " +
                    String(take[5], 1) + " st    " + String(take[7], 2) + "x" +
                    (take[38] > .5f ? "    REV" : ""));
    }
    choices.add("Keep current settings");
    choices.add("Generate 12 more and play first");
    choices.add("Restore original");
    menu(this, choices, [this](int action) { chooseTake(action); });
}
