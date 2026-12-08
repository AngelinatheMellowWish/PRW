cmake_minimum_required(VERSION 3.24)
project(PRW VERSION 0.5.1 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
enable_testing()
if (MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
include(cmake/Dependencies.cmake)

juce_add_console_app(PRW_PluginScanHost PRODUCT_NAME "PRW_PluginScanHost")
target_sources(PRW_PluginScanHost PRIVATE Source/PluginScanHostMain.cpp)
target_compile_features(PRW_PluginScanHost PRIVATE cxx_std_20)
target_compile_definitions(PRW_PluginScanHost PRIVATE
    JUCE_PLUGINHOST_VST3=1
    JUCE_USE_CURL=0
    JUCE_WEB_BROWSER=0
    JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_STRICT_REFCOUNTEDPOINTER=1)
target_link_libraries(PRW_PluginScanHost PRIVATE
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_recommended_warning_flags)

add_subdirectory(Source)

juce_add_console_app(PRW_SoundList PRODUCT_NAME "PRW_SoundList")
target_sources(PRW_SoundList PRIVATE Tools/SoundListMain.cpp)
target_compile_features(PRW_SoundList PRIVATE cxx_std_20)
target_link_libraries(PRW_SoundList PRIVATE PRW_Core juce::juce_gui_basics)
if(COMMAND prw_copy_fluidsynth_dlls)
    prw_copy_fluidsynth_dlls(PRW_SoundList)
endif()
if(COMMAND prw_copy_sfizz_dlls)
    prw_copy_sfizz_dlls(PRW_SoundList)
endif()

add_subdirectory(Tests)
juce_add_gui_app(PRW_App
    PRODUCT_NAME "PRW"
    COMPANY_NAME "PRW")
target_sources(PRW_App PRIVATE Source/main.cpp Source/UI/MainWindow.cpp)
target_link_libraries(PRW_App PRIVATE PRW_Core juce::juce_gui_basics)
add_dependencies(PRW_App PRW_PluginScanHost)
add_custom_command(TARGET PRW_App POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:PRW_PluginScanHost> $<TARGET_FILE_DIR:PRW_App>)
if(COMMAND prw_copy_fluidsynth_dlls)
    prw_copy_fluidsynth_dlls(PRW_App)
endif()
if(COMMAND prw_copy_sfizz_dlls)
    prw_copy_sfizz_dlls(PRW_App)
endif()
