#include <windows.h>
#include <pluginterfaces/base/ipluginbase.h>
#include <cstring>
#include <iostream>

// Probe the packaged ABI in a process that does not link the sampler.
int wmain(int argc, wchar_t **argv) {
    if (argc != 2)
        return 1;
    auto module = LoadLibraryW(argv[1]);
    if (!module) {
        std::cerr << "LoadLibraryW failed with " << GetLastError() << std::endl;
        return 2;
    }
    auto init = reinterpret_cast<bool (*)()>(GetProcAddress(module, "InitDll"));
    auto finish = reinterpret_cast<bool (*)()>(GetProcAddress(module, "ExitDll"));
    auto factory =
        reinterpret_cast<Steinberg::IPluginFactory *(*)()>(GetProcAddress(module, "GetPluginFactory"));
    if (!init || !finish || !factory || !init())
        return 3;
    bool found = false;
    if (auto *f = factory()) {
        for (int i = 0; i < f->countClasses(); ++i) {
            Steinberg::PClassInfo info{};
            if (f->getClassInfo(i, &info) != Steinberg::kResultOk)
                continue;
            std::cout << info.category << " / " << info.name << std::endl;
            if (std::strcmp(info.category, "Audio Module Class") == 0 &&
                std::strcmp(info.name, "DS BOY") == 0)
                found = true;
        }
        f->release();
    }
    const bool closed = finish();
    return FreeLibrary(module) && closed && found ? 0 : 4;
}
