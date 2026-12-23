// Included in Lab. All edits live on the message thread.
bool chosen(int index) const {
    return std::find(selected.begin(), selected.end(), index) != selected.end();
}
void bounded(Note &note) const {
    const double end = p.model.sample->duration();
    const double minimum = jmin(.01, end);
    note.start = jlimit(0., end - minimum, note.start);
    note.length = jlimit(minimum, jmax(minimum, end - note.start), note.length);
    note.key = jlimit(24, 119, note.key);
}
void generate(int kind) {
    if (!p.model.sample)
        return;
    auto &notes = p.model.notes;
    const double beat = 60 / p.model.tempo;
    const auto root = selected.empty()
                          ? Note{60, jmax(p.model.offset, left * p.model.sample->duration()), beat}
                          : notes[selected.front()];
    auto made = phrase(kind, root.key, root.start, beat, p.model.sample->duration());
    if (made.empty())
        return;
    remember();
    // The seed is already in the roll, so reuse it for the first event.
    if (!selected.empty() && kind != 6 && made.front().key == root.key) {
        int index = selected.front();
        selected = {index};
        if (kind <= 3)
            for (auto &note : made)
                note.length = root.length;
        else
            notes[index] = made.front();
        made.erase(made.begin());
    } else
        selected.clear();
    for (auto note : made) {
        selected.push_back(int(notes.size()));
        notes.push_back(note);
    }
    if (!selected.empty()) {
        int key = notes[selected.front()].key;
        if (key < base || key >= base + rows)
            base = jlimit(24, 120 - rows, key - rows / 3);
    }
    save();
    p.publish();
}
Project midiProject(int mode) const {
    auto result = p.model;
    if (mode == 2) {
        result.notes.clear();
        double first = result.sample->duration();
        for (auto i : selected) {
            result.notes.push_back(p.model.notes[i]);
            first = jmin(first, p.model.notes[i].start);
        }
        for (auto &n : result.notes)
            n.start -= first;
    } else if (mode == 3)
        result.notes = result.sample->notes;
    return result;
}
void midiMenu() {
    StringArray options = {"Edited roll", "Selected phrase from beat one", "Quick Grab detections"};
    auto source = p.model.sample;
    menu(this, options, [this, source](int mode) {
        if (source != p.model.sample)
            return;
        auto project = midiProject(mode);
        if (project.notes.empty()) {
            buttons[11]->setButtonText("NO NOTES");
            return;
        }
        int meter = jlimit(3, 4, int(p.params.state.getProperty("meter", 4)));
        choose(this, "Export MIDI", "*.mid", true, [this, project, meter](File f) {
            auto target = f.withFileExtension("mid");
            auto write = [this, project, meter, target] {
                const bool ok = writeMidi(project, target, meter);
                p.lastMidi = ok ? target : File();
                buttons[11]->setButtonText(ok ? "SAVED" : "FAILED");
            };
            if (target != f && target.exists())
                menu(this, {"Cancel", "Replace " + target.getFileName()}, [write](int response) {
                    if (response == 2)
                        write();
                });
            else
                write();
        });
    });
}
void dragGroup(int mouseX, int mouseY) {
    auto &notes = p.model.notes;
    if (drag < 0 || drag >= int(notes.size()) || !p.model.sample || undo.empty())
        return;
    const auto &before = undo.back();
    if (drag >= int(before.size())) {
        auto &note = notes[drag];
        note.length = time(mouseX) - note.start;
        bounded(note);
        return;
    }
    const auto end = p.model.sample->duration();
    double delta = time(mouseX) - time(downX);
    int shift = pitch(jlimit(top() + h(), top() + 2 * h() - 1, mouseY)) - downKey;
    for (int index : selected) {
        auto &n = before[index];
        delta = jlimit(resize ? jmin(.01, end) - n.length : -n.start, jmax(0., end - n.start - n.length),
                       delta);
        shift = jlimit(24 - n.key, 119 - n.key, shift);
    }
    for (int index : selected) {
        auto &n = notes[index];
        n = before[index];
        if (resize)
            n.length += delta;
        else {
            n.key += shift;
            n.start += delta;
        }
        bounded(n);
    }
}
