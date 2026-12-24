#include <iostream>
#define VERIFY(x)                                                                                          \
    do {                                                                                                   \
        if (!(x)) {                                                                                        \
            std::cerr << "Failed line " << __LINE__ << " : " << #x << std::endl;                           \
            return 1;                                                                                      \
        }                                                                                                  \
    } while (false)
#include "Foundation.h"
#include "Interface.h"
#include "Samples.h"
#include "Desk.h"
#include "Projects.h"
#include "Chopping.h"
#include "Tempo.h"
#include "Performance.h"
#include "SoundDesign.h"
#include "Playback.h"
#include "WaveExport.h"
#include "NoteLab.h"
#include "Workspaces.h"
#include "Skins.h"
#include "Realtime.h"
int testInstrument() {
    ScopedJuceInitialiser_GUI runtime;
    AudioFormatManager fm;
    fm.registerBasicFormats();
    auto directory = File::getCurrentWorkingDirectory().getChildFile("tests");
    VERIFY(testFoundation(directory) == 0);
    VERIFY(checkDesk(directory) == 0);
    VERIFY(checkSamples(directory) == 0);
    VERIFY(checkProjects(directory) == 0);
    VERIFY(checkChopping() == 0);
    VERIFY(checkTempo() == 0);
    VERIFY(checkPerformance() == 0);
    VERIFY(checkSoundDesign() == 0);
    VERIFY(checkMeters() == 0);
    VERIFY(checkPlayback() == 0);
    VERIFY(checkVariations() == 0);
    VERIFY(checkWaveExport(fm) == 0);
    VERIFY(checkLab() == 0);
    VERIFY(checkWorkspaces(directory) == 0);
    for (String ext : {"wav", "aiff", "flac", "ogg", "mp3"}) {
        std::unique_ptr<AudioFormatReader> r(fm.createReaderFor(directory.getChildFile("tone." + ext)));
        VERIFY(r && r->lengthInSamples >= 8192);
        AudioBuffer<float> b(1, 8192);
        VERIFY(r->read(&b, 0, 8192, 0, true, false));
        VERIFY(b.getMagnitude(0, 8192) > .02);
        std::cout << "Decoded " << ext << std::endl;
    }
    TemporaryFile appearance(".xml");
    Processor proc(appearance.getFile());
    proc.prepareToPlay(48000, 512);
    auto editor = std::unique_ptr<AudioProcessorEditor>(proc.createEditor());
    editor->setVisible(true); // JUCE excludes invisible roots from getComponentAt.
    VERIFY(editor->getWidth() == 945 && editor->getHeight() == 638);
    auto &panel = static_cast<SamplerFrame &>(*editor).panel;
    VERIFY(panel.desk.isVisible());
    panel.desk.run(7);
    for (auto size : {Point<int>(756, 510), Point<int>(945, 638), Point<int>(1260, 850)}) {
        editor->setSize(size.x, size.y);
        VERIFY(panel.getWidth() == 1260 && panel.getHeight() == 850);
        for (auto *button : panel.buttons) {
            auto point = editor->getLocalPoint(button, button->getLocalBounds().getCentre());
            VERIFY(editor->getComponentAt(point) == button);
        }
    }
    editor->setSize(945, 638);
    auto image = editor->createComponentSnapshot(editor->getLocalBounds());
    VERIFY(image.isValid());
    auto &project = proc.model;
    auto s = project.sample = std::make_shared<Sample>();
    s->rate = 48000;
    s->data.setSize(1, 192000);
    for (int i = 0; i < s->size(); i++)
        s->data.setSample(
            0, i, i % 24000 < 9600 ? float(.7 * sin(i * 440 * MathConstants<double>::twoPi / 48000)) : 0);
    Processor::Job job([](auto *) {});
    std::atomic<int> percent{};
    VERIFY(s->analyse(&job, 0, 0, percent));
    VERIFY(std::abs(s->bpm - 120) < 1);
    VERIFY(!s->notes.empty() && s->notes.front().key == 69);
    project.notes = s->notes;
    ChopOptions equal;
    equal.bars = 2;
    equal.minimum = .01;
    VERIFY(project.chop(equal));
    VERIFY(project.cuts.size() == 9 && project.cuts[1] == 24000);
    VERIFY(checkRealtime(project) == 0);
    proc.publish();
    auto capture = [](Component &c, String name) {
        FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile(name + ".png"));
        return PNGImageFormat().writeImageToStream(c.createComponentSnapshot(c.getLocalBounds()), out);
    };
    proc.estimate = s->detected;
    proc.status = proc.tempoMessage();
    s->file = directory.getChildFile("Pulse.wav");
    panel.deskButton.onClick();
    panel.desk.view.setRegion(25500,76500);
    VERIFY(capture(*editor, "WaveEditor"));
    panel.desk.run(7);
    VERIFY(checkInterface(panel, proc) == 0);
    editor->resized();
    // Exercise a live slice and a held effect before taking the smaller snapshot.
    AudioBuffer<float> preview(2, 2048);
    MidiBuffer keys;
    keys.addEvent(MidiMessage::noteOn(1, 63, 1.f), 0);
    keys.addEvent(MidiMessage::noteOn(1, 60, 1.f), 0);
    proc.processBlock(preview, keys);
    VERIFY(proc.fx == 2 && proc.keys == 1 && proc.head > 0);
    editor->setSize(945, 638);
    VERIFY(capture(*editor, "Compact"));
    proc.set(33, 1);
    keys.addEvent(MidiMessage::allSoundOff(1), 0);
    keys.addEvent(MidiMessage::noteOn(1, 61, 1.f), 1);
    proc.processBlock(preview, keys);
    VERIFY(proc.keys == 2 && proc.fx == 0);
    editor->setSize(1680, 1050);
    VERIFY(capture(*editor, "Large"));
    proc.set(33, 0);
    keys.addEvent(MidiMessage::allSoundOff(1), 0);
    proc.processBlock(preview, keys);
    VERIFY(proc.keys == 0 && proc.soundingKey == -1);
    VERIFY(preview.getMagnitude(0, preview.getNumSamples()) == 0);
    editor->setSize(1260, 850);
    VERIFY(capture(*editor, "Sampler"));
    Lab lab(proc);
    VERIFY(capture(lab, "NoteLab"));
    VERIFY(checkSkins(proc, panel, lab) == 0);
    proc.prepareToPlay(48000, 512);
    auto &hostEditor = panel;
    hostEditor.showLab(true);
    VERIFY(capture(*proc.workspace, "Docked"));
    proc.workspace->close();
    int white = 0, black = 0;
    for (int k = 60; k < 96; k++) {
        if (mapping(k) > 0) {
            ++white;
            VERIFY(mapping(k) == white);
        } else {
            ++black;
            VERIFY(mapping(k) == -black);
        }
    }
    VERIFY(white == 21 && black == 15);
    AudioBuffer<float> audio(2, 512);
    MidiBuffer events;
    events.addEvent(MidiMessage::noteOn(1, 60, 1.f), 128);
    proc.processBlock(audio, events);
    VERIFY(audio.getMagnitude(0, 128) == 0 && audio.getMagnitude(128, 384) > .1);
    auto settings = proc.values();
    for (int k = 60; k < 96; k++)
        if (mapping(k) < 0) {
            Engine e;
            e.prepare(48000, settings);
            e.event(project, {k, 1});
            e.event(project, {60, 1, -2});
            VERIFY(e.fx == (1 << (-mapping(k) - 1)));
            for (int i = 0; i < 30000; i++) {
                float out[2]{};
                e.frame(project, settings, 120, out);
                VERIFY(std::isfinite(out[0]) && std::isfinite(out[1]));
            }
            e.event(project, {k, 0});
            VERIFY(e.fx == 0);
        }
    TemporaryFile wav(".wav"), mid(".mid");
    VERIFY(renderWave(proc, project, settings, wav.getFile(), -2, 48000, 24, false, false, 120, 0));
    std::unique_ptr<AudioFormatReader> result(fm.createReaderFor(wav.getFile()));
    VERIFY(result && result->lengthInSamples == 192000 && result->bitsPerSample == 24);
    TemporaryFile cleanWav(".wav");
    settings[34] = settings[37] = 1;
    VERIFY(renderWave(proc, project, settings, cleanWav.getFile(), -2, 48000, 24, false, false,
                      project.tempo * 1.5, 0));
    result.reset(fm.createReaderFor(cleanWav.getFile()));
    VERIFY(result && result->lengthInSamples == 128000);
    VERIFY(writeMidi(project, mid.getFile()));
    MidiFile midi;
    FileInputStream input(mid.getFile());
    VERIFY(midi.readFrom(input) && midi.getNumTracks() == 1);
    std::cout << "DS BOY checks passed" << std::endl;
    return 0;
}
