// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <memory>

#include <juce_gui_basics/juce_gui_basics.h>

#include "Audio/MixerModel.h"
#include "Pattern/ClipLauncher.h"
#include "Pattern/SectionProvider.h"
#include "Persistence/ProjectHistory.h"
#include "Persistence/ProjectSerializer.h"
#include "Session/ArrangementModel.h"
#include "UI/ArrangementView.h"
#include "UI/DualViewState.h"
#include "UI/EffectPanel.h"
#include "UI/Mixer.h"
#include "UI/PianoRoll.h"
#include "UI/PianoRollModel.h"
#include "UI/PrwLookAndFeel.h"
#include "UI/SessionView.h"
#include "UI/StepSequencerModel.h"
#include "UI/StepSequencerView.h"

namespace prw {

class AppRuntime;
class ProjectSession;

enum class EditorView {
    Mixer,
    Steps,
    Piano
};

class MainComponent : public juce::Component, private juce::Timer {
public:
    explicit MainComponent (AppRuntime* runtime = nullptr);
    ~MainComponent() override;

    void setView (MainView view);
    MainView currentView() const;

    void setEditorView (EditorView view);
    EditorView currentEditorView() const;

    ArrangementModel& arrangement();
    ClipLauncher& session();
    MixerModel& mixer();

    ProjectData captureProject() const;
    void applyProject (const ProjectData& project);
    bool canClose();
    void newProject();
    bool openProjectFile (const juce::File& file, juce::String& error);
    bool saveProjectFile (const juce::File& file, juce::String& error);
    bool saveProject (juce::String& error);
    bool saveProjectAs();
    bool importMidiFile (const juce::File& file, const juce::String& name,
                         juce::String& error);
    void showExamplesDialog();

    void resized() override;
    bool keyPressed (const juce::KeyPress& key) override;
    void timerCallback() override;

private:
    void refreshVelocityLayers();
    void syncTimeSignatureControl (int numerator, int denominator);
    void markProjectDirty();
    void refreshPianoTrackBox();
    juce::String trackInstrumentLabel (int trackIndex) const;
    void loadExampleFile (const juce::String& fileName, const juce::String& title);
    void switchPianoTrack (int trackIndex);
    void applyPianoRollToEngine();
    void materializeArrangementPlayback();
    bool undoProject();
    bool redoProject();
    void resetProjectHistory();
    void updateProjectLabel();
    void applyLanguage();
    void refreshRecentProjects();
    bool confirmDiscardChanges();
    void showProjectError (const juce::String& message);
    void setStatusMessage (const juce::String& message);
    void createDefaultContent();
    void moveTrack (int from, int to);
    void deleteTrackAt (int index);
    void toggleGroupCollapse (const juce::String& group);
    void showTrackManager (const juce::String& trackId);
    void showFileMenu();
    void showViewMenu();
    void showSynthDialog();
    void applySynthProgram (int trackIndex, int program);
    void showAutomationDialog();
    void showAutomationLaneEditor();
    void showBatchTrackDialog();
    void applyAutomationAtBeat (double beat);
    void writeAutomationPoint (AutomationTarget target, int trackIndex, int effectIndex,
                               const juce::String& paramId, float value,
                               float minValue, float maxValue);
    void importAudioClip();
    void relinkMissingAudioAssets();
    void captureSessionRecordings();
    void showRecordMenu();
    void showInstrumentMenu();
    void showTrackMenu();
    void showHelpMenu();
    void openDocumentationFile (const juce::String& fileName);
    void showPreferencesDialog();

    ProjectData makeDefaultProject() const;

    PrwLookAndFeel lookAndFeel_;
    ArrangementModel arrangement_;
    ClipLauncher session_ { 8, 4 };
    MixerModel mixer_;
    AutomationModel automation_;
    bool automationWrite_ = false;
    SectionProvider sections_;
    PianoRollModel pianoRoll_;
    std::vector<PianoRollModel> trackPianoRolls_;
    std::vector<juce::String> trackInstrumentLabels_;
    int pianoTrack_ = 0;
    StepSequencerModel steps_ { 1, 480, 4 };
    DualViewState view_;
    EditorView editor_ = EditorView::Steps;
    AppRuntime* runtime_ = nullptr;
    std::unique_ptr<ProjectSession> projectSession_;
    ProjectHistory history_;
    bool restoringHistory_ = false;
    juce::TextButton newButton_ { "New" };
    juce::TextButton openButton_ { "Open" };
    juce::TextButton saveButton_ { "Save" };
    juce::TextButton saveAsButton_ { "Save As" };
    juce::TextButton recoverButton_ { "Recover" };
    juce::ComboBox recentBox_;
    juce::ComboBox pianoTrackBox_;
    juce::Slider tempoSlider_;
    juce::ComboBox timeSigBox_;
    juce::TextButton metronomeButton_ { "Click" };
    juce::Slider metronomeVolumeSlider_;
    juce::TextButton metronomeEmphasisButton_ { "Emph" };
    juce::Label transportLabel_;
    juce::Label projectLabel_;
    juce::Label statusLabel_;
    juce::StringArray recentPaths_;
    int autosaveTicks_ = 0;
    bool crashedSession_ = false;
    bool lastTransportPlaying_ = false;
    juce::TextButton playButton_ { "Play" };
    juce::TextButton recordButton_ { "Record" };
    juce::TextButton punchButton_ { "Punch" };
    juce::TextButton punchRangeButton_ { "Punch Range" };
    juce::ComboBox countInBox_;
    juce::ComboBox inputBox_;
    juce::TextButton monitorButton_ { "Monitor" };
    juce::TextButton gainButton_ { "Gain" };
    juce::TextButton takesButton_ { "Takes" };
    juce::TextButton armButton_ { "Arm" };
    juce::TextButton instrumentButton_ { "Inst" };
    juce::TextButton browseButton_ { "Browse" };
    juce::TextButton mappingButton_ { "Map" };
    juce::TextButton catalogButton_ { "Catalog" };
    juce::TextButton vst3Button_ { "VST3" };
    juce::TextButton pluginsButton_ { "FX" };
    juce::TextButton midiButton_ { "MIDI" };
    juce::TextButton examplesButton_ { "Examples" };
    juce::TextButton addTrackButton_ { "+ Track" };
    juce::TextButton removeTrackButton_ { "- Track" };
    juce::TextButton addSceneButton_ { "+ Scene" };
    juce::TextButton removeSceneButton_ { "- Scene" };
    juce::TextButton arrangementButton_ { "Arrangement" };
    juce::TextButton sessionButton_ { "Session" };
    juce::TextButton mixerButton_ { "Mixer" };
    juce::TextButton stepsButton_ { "Steps" };
    juce::TextButton pianoButton_ { "Piano" };
    juce::TextButton exportButton_ { "Export" };
    juce::TextButton fileMenuButton_ { "File" };
    juce::TextButton viewMenuButton_ { "View" };
    juce::TextButton recordMenuButton_ { "Recording" };
    juce::TextButton instrumentMenuButton_ { "Instruments" };
    juce::TextButton trackMenuButton_ { "Tracks" };
    juce::TextButton helpMenuButton_ { "Help" };
    std::unique_ptr<ArrangementView> arrangementView_;
    std::unique_ptr<SessionView> sessionView_;
    std::unique_ptr<MixerView> mixerView_;
    std::unique_ptr<StepSequencerView> stepView_;
    std::unique_ptr<PianoRollView> pianoView_;
    std::unique_ptr<EffectPanel> effectPanel_;
};

} // namespace prw
