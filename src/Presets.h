void presets() {
    menu(this,
         {"Factory • Default", "Factory • Dust", "Factory • Wide Dub", "Save project preset",
          "Open project preset"},
         [this](int n) {
             if (n <= 3) {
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
Values original{};
bool variations = false;
void randomise() {
    if (!variations) {
        original = p.values();
        variations = true;
    }
    StringArray choices = {"Restore original"};
    for (int i = 1; i <= 12; i++)
        choices.add("Take " + String(i));
    menu(this, choices, [this](int i) {
        for (int k : {5, 7, 10, 38, 24, 0})
            p.set(k, original[k]);
        if (i == 1) {
            variations = false;
            return;
        }
        Random rng((int64)i * 67891);
        p.set(5, float(rng.nextInt(13) - 6));
        p.set(7, .75f + rng.nextFloat() * .5f);
        p.set(10, float(1200 + rng.nextInt(18000)));
        p.set(38, rng.nextBool() ? 1.f : 0.f);
        p.set(24, rng.nextFloat() * .08f);
        p.set(0, rng.nextFloat() * .8f);
        p.send({60, 1, wave.selected});
    });
}
