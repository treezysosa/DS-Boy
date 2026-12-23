void managePreset(File file) {
    menu(this, {"Load " + file.getFileNameWithoutExtension(), "Rename or move", "Move to Recycle Bin"},
         [this, file](int action) {
             if (action == 1) {
                 if (!PresetFiles::open(p, file))
                     p.status = "Cannot open preset";
             } else if (action == 2) {
                 choose(
                     this, "Rename preset / choose a new name", "*.dsboy", true,
                     [this, file](File dest) {
                         p.status = PresetFiles::rename(file, dest.withFileExtension("dsboy"))
                                        ? "Preset renamed"
                                        : "Rename failed / choose unused name";
                     },
                     file);
             } else {
                 menu(this, {"Cancel", "Recycle " + file.getFileName()}, [this, file](int confirmation) {
                     if (confirmation == 2)
                         p.status =
                             PresetFiles::remove(file) ? "Preset recycled" : "Could not recycle preset";
                 });
             }
         });
}
void savePreset(File file) {
    storeUI();
    p.status = PresetFiles::save(p, file) ? "Saved " + file.getFileName() : "Save failed";
}
void presets() {
    auto folder = PresetFiles::folder();
    auto files = PresetFiles::list(folder);
    StringArray choices = {"Factory / Default", "Factory / Dust", "Factory / Wide Dub",
                           "Save project preset", "Browse or manage preset"};
    for (const auto &file : files)
        choices.add("User / " + file.getFileNameWithoutExtension());
    menu(this, choices, [this, folder, files](int n) {
        if (n > 5) {
            managePreset(files[n - 6]);
            return;
        }
        if (n <= 3) {
            p.variations = {};
            p.controllers.learning = -1;
            p.send({60, 0, -1, variationSource});
            for (int i = 0; i < N; ++i)
                p.set(i, controls[i].init);
            if (n == 2) {
                p.set(0, .55f);
                p.set(15, 8);
                p.set(16, 4);
                p.set(17, 1);
                p.set(18, .7f);
            }
            if (n == 3) {
                p.set(21, .45f);
                p.set(22, 1);
                p.set(23, .75f);
                p.set(20, .65f);
            }
            return;
        }
        auto initial = folder.createDirectory().wasOk() ? folder : File();
        choose(
            this, "DS BOY project", "*.dsboy", n == 4,
            [this, n](File f) {
                if (n == 5) {
                    if (f.hasFileExtension("dsboy"))
                        managePreset(f);
                    return;
                }
                auto target = f.withFileExtension("dsboy");
                if (target != f && target.exists()) {
                    menu(this, {"Cancel", "Replace " + target.getFileName()}, [this, target](int answer) {
                        if (answer == 2)
                            savePreset(target);
                    });
                } else
                    savePreset(target);
            },
            initial);
    });
}
void controllerMenu() {
    auto &cc = p.controllers;
    StringArray items = {"Cancel learn", "Reset mappings to CC1 cutoff"};
    for (int i = 0; i < N; ++i)
        if (Controllers::dial(i)) {
            int number = cc.number[i];
            items.add(String(controls[i].id) + (number < 0 ? String() : "  /  CC " + String(number)));
        }
    menu(this, items, [this](int action) {
        auto &map = p.controllers;
        map.learning = -1;
        if (action <= 2) {
            if (action == 2)
                map.reset();
            p.status = action == 2 ? "Mappings reset" : "Learn cancelled";
            return;
        }
        int id = action == 36 ? delayMix : action - 3;
        menu(this, {"Learn " + String(controls[id].id), "Unassign " + String(controls[id].id)},
             [this, id](int n) {
                 if (n == 1) {
                     p.controllers.learning = id;
                     p.status = "Move a CC / " + String(controls[id].id);
                 } else {
                     p.controllers.bind(id, -1);
                     p.status = "Unassigned " + String(controls[id].id);
                 }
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
