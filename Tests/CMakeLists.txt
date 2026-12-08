juce_add_console_app(PRW_Tests)
juce_generate_juce_header(PRW_Tests)
target_compile_features(PRW_Tests PRIVATE cxx_std_20)
target_sources(PRW_Tests PRIVATE TestMain.cpp AutomationModelTests.cpp EngineTests.cpp DeviceManagerTests.cpp TransportTests.cpp FluidSynthTests.cpp InstrumentSourceTests.cpp DrumKitMapTests.cpp PatternTests.cpp StepSequencerTests.cpp DrumPatternGeneratorTests.cpp FaderRhythmTests.cpp GrooveLibraryTests.cpp SectionTests.cpp VirtualDrummerTests.cpp AutoDrumRegionTests.cpp InstrumentRegistryTests.cpp ArticulationMapperTests.cpp StringCatalogTests.cpp SfzSourceTests.cpp FollowActionTests.cpp ClipLauncherTests.cpp ArrangementViewModelTests.cpp DualViewStateTests.cpp EngineBridgeTests.cpp UITests.cpp EditorViewModelTests.cpp MixerTests.cpp RecordingTests.cpp ExportTests.cpp BuiltinEffectTests.cpp MixerViewTests.cpp EffectPanelTests.cpp PluginScannerTests.cpp BuiltinEffectPluginTests.cpp PluginHostTests.cpp ProjectSerializerTests.cpp ProjectSessionTests.cpp ProjectHistoryTests.cpp PluginSettingsTests.cpp PluginBlacklistTests.cpp MidiImporterTests.cpp ExamplesTests.cpp AppLogTests.cpp AutosaveTests.cpp PerformanceTests.cpp InstrumentPluginTests.cpp SfizzTests.cpp SessionPlaybackTests.cpp EditRenderTests.cpp AllocationGuardTests.cpp LocalisationTests.cpp AudioRegressionTests.cpp)
target_include_directories(PRW_Tests PRIVATE ${CMAKE_SOURCE_DIR}/Source)
target_compile_definitions(PRW_Tests PRIVATE PRW_ASSETS_DIR="${CMAKE_SOURCE_DIR}/Assets/test")
target_link_libraries(PRW_Tests PRIVATE
    PRW_Core Catch2::Catch2 juce::juce_recommended_warning_flags juce::juce_cryptography FluidSynth::fluidsynth)
prw_copy_fluidsynth_dlls(PRW_Tests)
if(TARGET sfizz::sfizz)
    target_link_libraries(PRW_Tests PRIVATE sfizz::sfizz)
    prw_copy_sfizz_dlls(PRW_Tests)
endif()
if(TARGET PRW_PluginScanHost)
    add_dependencies(PRW_Tests PRW_PluginScanHost)
    add_custom_command(TARGET PRW_Tests POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:PRW_PluginScanHost> $<TARGET_FILE_DIR:PRW_Tests>)
endif()

include(Catch)
catch_discover_tests(PRW_Tests)




