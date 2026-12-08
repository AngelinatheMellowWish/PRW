add_library(PRW_Core STATIC Core/EngineContext.cpp Audio/DeviceManager.cpp Audio/TransportController.cpp Audio/MixerModel.cpp Audio/RecordingController.cpp Audio/Exporter.cpp Audio/Effects/BuiltinEffects.cpp Plugins/PluginManager.cpp Plugins/PluginScanner.cpp Plugins/PluginSettings.cpp Plugins/PluginBlacklist.cpp Plugins/BuiltinEffectPlugin.cpp Plugins/InstrumentPlugin.cpp Plugins/ProgramChangePlugin.cpp Plugins/PluginHost.cpp Automation/AutomationModel.cpp Persistence/ProjectSerializer.cpp Persistence/ProjectSession.cpp Persistence/ProjectHistory.cpp Core/AutosaveService.cpp Core/AppLog.cpp Sound/DrumKitMap.cpp Sound/InstrumentDescriptor.cpp Sound/InstrumentRegistry.cpp Sound/KeySwitchMap.cpp Sound/ArticulationMapper.cpp Sound/StringCatalog.cpp Sound/SfzSource.cpp Sound/FluidSynthEngine.cpp Sound/FluidSynthSource.cpp Pattern/Pattern.cpp Pattern/StepSequencer.cpp Pattern/DrumPatternGenerator.cpp Pattern/FaderRhythm.cpp Pattern/GrooveLibrary.cpp Pattern/Section.cpp Pattern/SectionProvider.cpp Pattern/VirtualDrummer.cpp Pattern/AutoDrumRegion.cpp Pattern/FollowAction.cpp Pattern/ClipLauncher.cpp Session/ArrangementModel.cpp Session/EngineBridge.cpp Session/MidiImporter.cpp UI/Theme.cpp UI/PrwLookAndFeel.cpp UI/Localisation.cpp UI/ArrangementView.cpp UI/SessionView.cpp UI/MainComponent.cpp UI/PianoRollModel.cpp UI/StepSequencerModel.cpp UI/PianoRoll.cpp UI/StepSequencerView.cpp UI/Mixer.cpp UI/EffectPanel.cpp UI/ExportDialog.cpp UI/PunchRangeDialog.cpp UI/InputGainDialog.cpp UI/TakeManagerDialog.cpp UI/RecordArmDialog.cpp UI/InstrumentDialog.cpp UI/InstrumentBrowserDialog.cpp UI/MappingDialog.cpp UI/CatalogDialog.cpp UI/PluginDialog.cpp UI/AppRuntime.cpp Sound/SfizzSource.cpp Session/EditExporter.cpp)
target_include_directories(PRW_Core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(PRW_Core PRIVATE PRW_DEV_ASSETS_DIR="${CMAKE_SOURCE_DIR}/Assets/test")
target_compile_features(PRW_Core PUBLIC cxx_std_20)
target_compile_definitions(PRW_Core PUBLIC
    JUCE_PLUGINHOST_VST3=1
    JUCE_USE_CURL=0
    JUCE_WEB_BROWSER=0
    JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_STRICT_REFCOUNTEDPOINTER=1
    TRACKTION_ENABLE_TIMESTRETCH_SOUNDTOUCH=1)
target_link_libraries(PRW_Core PUBLIC
    tracktion::tracktion_core tracktion::tracktion_engine tracktion::tracktion_graph
    juce::juce_audio_devices juce::juce_audio_processors juce::juce_audio_utils juce::juce_audio_formats
    juce::juce_gui_extra)
target_link_libraries(PRW_Core PRIVATE FluidSynth::fluidsynth)
if(TARGET sfizz::sfizz)
    target_link_libraries(PRW_Core PRIVATE sfizz::sfizz)
    target_compile_definitions(PRW_Core PUBLIC PRW_HAS_SFIZZ=1)
endif()

