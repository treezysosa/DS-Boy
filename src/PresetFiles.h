struct PresetFiles {
    static File folder() {
        return File::getSpecialLocation(File::userDocumentsDirectory).getChildFile("DS BOY/Presets");
    }
    static Array<File> list(const File &root) {
        auto files = root.findChildFiles(File::findFiles, false, "*.dsboy");
        files.sort();
        return files;
    }
    static bool save(Processor &p, File dest) {
        if (!dest.hasFileExtension("dsboy") || dest.isDirectory())
            return false;
        MemoryBlock bytes;
        p.getStateInformation(bytes);
        return bytes.getSize() > 0 && dest.replaceWithData(bytes.getData(), bytes.getSize());
    }
    static bool open(Processor &p, const File &file) {
        MemoryBlock bytes;
        return file.hasFileExtension("dsboy") && file.getSize() > 0 && file.getSize() <= 64 * 1024 * 1024 &&
               file.loadFileAsData(bytes) && p.queueState(bytes.getData(), int(bytes.getSize()));
    }
    static bool rename(const File &from, const File &to) {
        return from.existsAsFile() && from.hasFileExtension("dsboy") && to.hasFileExtension("dsboy") &&
               !to.exists() && from.moveFileTo(to);
    }
    static bool remove(const File &file) {
        return file.hasFileExtension("dsboy") && file.existsAsFile() && file.moveToTrash();
    }
};
