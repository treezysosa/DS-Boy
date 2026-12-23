String encode(const Project &p) {
    StringArray cuts, notes;
    for (int i : p.cuts)
        cuts.add(String(i));
    for (auto n : p.notes)
        notes.add(String(n.key) + "," + String(n.start, 6) + "," + String(n.length, 6) + "," +
                  String(n.velocity) + "," + String(n.confidence));
    return cuts.joinIntoString(",") + "|" + notes.joinIntoString(";");
}
void decode(Project &p, String str) {
    p.cuts.clear();
    p.notes.clear();
    for (auto x : StringArray::fromTokens(str.upToFirstOccurrenceOf("|", false, false), ",", "")) {
        int i = x.getIntValue();
        if (i >= 0 && i <= p.sample->size() && (p.cuts.empty() || i > p.cuts.back()))
            p.cuts.push_back(i);
    }
    if (p.cuts.empty() || p.cuts.front() != 0 || p.cuts.back() != p.sample->size())
        p.cuts = {0, p.sample->size()};
    for (auto x : StringArray::fromTokens(str.fromFirstOccurrenceOf("|", false, false), ";", "")) {
        auto a = StringArray::fromTokens(x, ",", "");
        if (a.size() == 5)
            p.notes.push_back({jlimit(0, 127, a[0].getIntValue()), a[1].getDoubleValue(),
                               a[2].getDoubleValue(), jlimit(1, 127, a[3].getIntValue()),
                               a[4].getFloatValue()});
    }
}
