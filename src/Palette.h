#pragma once
struct Palette {
    const char *name;
    Colour primary, secondary, highlight;
    Colour accent(int slot) const {
        return slot % 3 == 0 ? primary : slot % 3 == 1 ? secondary : highlight;
    }
    Colour heat(float level) const {
        if (level < .4f)
            return Colour(0xff070b13).interpolatedWith(secondary.darker(.9f), level / .4f);
        if (level < .78f)
            return secondary.darker(.9f).interpolatedWith(primary, (level - .4f) / .38f);
        return primary.interpolatedWith(highlight.brighter(.45f), (level - .78f) / .22f);
    }
};

struct ThemeManager : ChangeBroadcaster {
    inline static const std::array<Palette, 10> palettes = {
        {{"AQUA BOY", Colour(0xff56f5cf), Colour(0xff56cafa), Colour(0xffacffef)},
         {"PURPLE HAZE", Colour(0xffbd91ff), Colour(0xff987aff), Colour(0xffecacff)},
         {"RED ALERT", Colour(0xffff625e), Colour(0xfffa456b), Colour(0xffffa085)},
         {"MATRIX GREEN", Colour(0xff70ff55), Colour(0xff3ee994), Colour(0xffc3ff70)},
         {"BLUE NEON", Colour(0xff56acff), Colour(0xff818aff), Colour(0xff7be4ff)},
         {"PINK PANTHER", Colour(0xffff75c5), Colour(0xffff58a4), Colour(0xffffb7e5)},
         {"SUNSET ORANGE", Colour(0xffff964d), Colour(0xffff7461), Colour(0xffffc356)},
         {"GOLD EDITION", Colour(0xffffd36b), Colour(0xffdfac49), Colour(0xffffeaad)},
         {"ICE WHITE", Colour(0xfff1faff), Colour(0xffb9cde2), Colour(0xffd2f4ff)},
         {"RGB CHAOS", Colour(0xff54ff9a), Colour(0xffff577f), Colour(0xff62b6ff)}}};
    static File preferences() {
        return File::getSpecialLocation(File::userApplicationDataDirectory)
            .getChildFile("DS BOY/Appearance.xml");
    }
    const File file;
    int manual = 0, active = 0;
    bool randomStartup = false;
    static bool valid(int index) { return index >= 0 && index < int(palettes.size()); }
    static int next(int previous, Random &rng) {
        if (!valid(previous))
            return rng.nextInt(int(palettes.size()));
        return (previous + 1 + rng.nextInt(int(palettes.size()) - 1)) % int(palettes.size());
    }
    explicit ThemeManager(File path) : file(path) {
        if (!file.existsAsFile() || file.getSize() > 4096)
            return;
        if (auto xml = XmlDocument::parse(file); xml && xml->hasTagName("Appearance")) {
            int saved = xml->getIntAttribute("manual");
            active = manual = valid(saved) ? saved : 0;
            randomStartup = xml->getBoolAttribute("random");
            if (randomStartup) {
                Random rng;
                active = next(xml->getIntAttribute("last", manual), rng);
                persist(manual, true, active);
            }
        }
    }
    const Palette &current() const { return palettes[size_t(active)]; }
    void preview(int index) {
        if (!valid(index) || index == active)
            return;
        active = index;
        sendSynchronousChangeMessage();
    }
    bool save(int index, bool random) {
        if (!valid(index) || !persist(index, random, random ? active : index))
            return false;
        manual = index;
        randomStartup = random;
        if (!random)
            preview(manual);
        return true;
    }

  private:
    bool persist(int index, bool random, int last) const {
        if (file.getParentDirectory().createDirectory().failed())
            return false;
        XmlElement xml("Appearance");
        xml.setAttribute("manual", index);
        xml.setAttribute("random", int(random));
        xml.setAttribute("last", last);
        return xml.writeTo(file);
    }
};
