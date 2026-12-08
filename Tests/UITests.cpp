// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <juce_gui_basics/juce_gui_basics.h>

#include "Session/ArrangementModel.h"
#include "UI/ArrangementView.h"
#include "UI/MainComponent.h"
#include "UI/PianoRollModel.h"

using namespace prw;
using Catch::Approx;

TEST_CASE ("main component toggles arrangement and session views")
{
    juce::ScopedJuceInitialiser_GUI gui;

    MainComponent component;

    REQUIRE (component.getNumChildComponents() >= 10);
    REQUIRE (component.currentView() == MainView::Arrangement);

    component.setView (MainView::Session);
    REQUIRE (component.currentView() == MainView::Session);

    component.setView (MainView::Arrangement);
    REQUIRE (component.currentView() == MainView::Arrangement);
}

TEST_CASE ("main component docked editors switch")
{
    juce::ScopedJuceInitialiser_GUI gui;

    MainComponent component;

    REQUIRE (component.currentEditorView() == EditorView::Steps);

    component.setEditorView (EditorView::Mixer);
    REQUIRE (component.currentEditorView() == EditorView::Mixer);

    component.setEditorView (EditorView::Piano);
    REQUIRE (component.currentEditorView() == EditorView::Piano);

    component.setEditorView (EditorView::Steps);
    REQUIRE (component.currentEditorView() == EditorView::Steps);

    REQUIRE (component.mixer().size() == 4);
}

TEST_CASE ("arrangement follow only scrolls forward past the right edge")
{
    juce::ScopedJuceInitialiser_GUI gui;

    ArrangementModel model;
    model.setZoom (48.0);
    ArrangementView view (model);
    view.setBounds (0, 0, 800, 400);

    const auto visibleBeats = (800.0 - 190.0) / 48.0;

    REQUIRE (view.followPlayhead());
    view.ensurePlayheadVisible (5.0);
    REQUIRE (view.viewStartBeat() == Approx (0.0));
    REQUIRE_FALSE (view.isManualScrollHeld());

    view.scrollByBeats (40.0);
    REQUIRE (view.viewStartBeat() == Approx (40.0));
    REQUIRE (view.isManualScrollHeld());

    view.ensurePlayheadVisible (5.0);
    REQUIRE (view.viewStartBeat() == Approx (40.0));
    REQUIRE (view.isManualScrollHeld());

    view.ensurePlayheadVisible (40.0 + visibleBeats + 1.0);
    REQUIRE (view.viewStartBeat() == Approx (41.0 + visibleBeats * 0.9));
    REQUIRE_FALSE (view.isManualScrollHeld());

    const auto held = view.viewStartBeat();
    view.setFollowPlayhead (false);
    view.ensurePlayheadVisible (held + visibleBeats + 100.0);
    REQUIRE (view.viewStartBeat() == Approx (held));

    view.setFollowPlayhead (true);
    view.ensurePlayheadVisible (held);
    REQUIRE (view.viewStartBeat() == Approx (held));
}

TEST_CASE ("arrangement pitch preview paints and toggles")
{
    juce::ScopedJuceInitialiser_GUI gui;

    ArrangementModel model;
    REQUIRE (model.addTrack ("a", "A", "Rhythm", "#ff8800"));

    ArrangementClip clip;
    clip.id = "clip";
    clip.trackId = "a";
    clip.startBeat = 0.0;
    clip.lengthBeats = 8.0;
    juce::String error;
    REQUIRE (model.addClip (clip, error));

    PianoRollModel roll;
    REQUIRE (roll.addNote (60, 0.0, 1.0) > 0);
    REQUIRE (roll.addNote (72, 2.0, 1.0, 30) > 0);

    ArrangementView view (model);
    view.setBounds (0, 0, 640, 200);
    view.pitchData = [&roll] (int trackIndex)
    {
        return trackIndex == 0 ? &roll : nullptr;
    };

    REQUIRE (view.notePreviewInClips());
    REQUIRE (view.trackPitchRuler());

    juce::Image image (juce::Image::ARGB, 640, 200, true);
    juce::Graphics graphics (image);
    view.paint (graphics);

    view.setNotePreviewInClips (false);
    view.setTrackPitchRuler (false);
    REQUIRE_FALSE (view.notePreviewInClips());
    REQUIRE_FALSE (view.trackPitchRuler());
    view.paint (graphics);
}

namespace {

bool hasChildWithTitle (juce::Component& parent, const juce::String& title)
{
    for (int i = 0; i < parent.getNumChildComponents(); ++i)
    {
        auto* child = parent.getChildComponent (i);

        if (child == nullptr)
            continue;

        if (child->getTitle() == title || hasChildWithTitle (*child, title))
            return true;
    }

    return false;
}

juce::Component* findChildWithTitle (juce::Component& parent, const juce::String& title)
{
    for (int i = 0; i < parent.getNumChildComponents(); ++i)
    {
        auto* child = parent.getChildComponent (i);

        if (child == nullptr)
            continue;

        if (child->getTitle() == title)
            return child;

        if (auto* found = findChildWithTitle (*child, title))
            return found;
    }

    return nullptr;
}

juce::TextButton* findTextButton (juce::Component& parent, const juce::String& text)
{
    for (int i = 0; i < parent.getNumChildComponents(); ++i)
    {
        auto* child = parent.getChildComponent (i);

        if (child == nullptr)
            continue;

        if (auto* button = dynamic_cast<juce::TextButton*> (child))
            if (button->getButtonText() == text)
                return button;

        if (auto* found = findTextButton (*child, text))
            return found;
    }

    return nullptr;
}

} // namespace

TEST_CASE ("main component exposes accessibility metadata")
{
    juce::ScopedJuceInitialiser_GUI gui;

    MainComponent component;

    REQUIRE (component.getTitle().isNotEmpty());
    REQUIRE (component.getDescription().isNotEmpty());

    REQUIRE (hasChildWithTitle (component, "Arrangement timeline"));
    REQUIRE (hasChildWithTitle (component, "Session clip launcher"));
    REQUIRE (hasChildWithTitle (component, "Mixer"));
    REQUIRE (hasChildWithTitle (component, "Step sequencer"));
    REQUIRE (hasChildWithTitle (component, "Piano roll"));
}

TEST_CASE ("main component keyboard shortcuts and focus order")
{
    juce::ScopedJuceInitialiser_GUI gui;

    MainComponent component;

    auto* playButton = findTextButton (component, "Play");
    REQUIRE (playButton != nullptr);
    REQUIRE (playButton->getExplicitFocusOrder() > 0);

    REQUIRE (component.keyPressed (juce::KeyPress (juce::KeyPress::spaceKey)));
}

TEST_CASE ("main component uses the PRW look and feel")
{
    juce::ScopedJuceInitialiser_GUI gui;

    MainComponent component;

    auto& lookAndFeel = component.getLookAndFeel();
    REQUIRE (dynamic_cast<PrwLookAndFeel*> (&lookAndFeel) != nullptr);

    juce::TextButton button { "Test" };
    button.setSize (80, 24);

    juce::Image image (juce::Image::ARGB, 80, 24, true);
    juce::Graphics graphics (image);

    lookAndFeel.drawButtonBackground (graphics, button, juce::Colours::grey, false, false);
    lookAndFeel.drawButtonBackground (graphics, button, juce::Colours::grey, true, true);
}

TEST_CASE ("arrangement scrolls overflowing tracks vertically")
{
    juce::ScopedJuceInitialiser_GUI gui;

    ArrangementModel model;

    for (int index = 0; index < 20; ++index)
        REQUIRE (model.addTrack ("t" + juce::String (index), "Track " + juce::String (index)));

    ArrangementView view (model);
    view.setBounds (0, 0, 800, 300);

    const auto maxScroll = view.maxVerticalScroll();
    INFO ("max vertical scroll = " << maxScroll);
    REQUIRE (maxScroll > 0);
    REQUIRE (view.verticalOffset() == 0);

    view.scrollVerticallyBy (100000);
    REQUIRE (view.verticalOffset() == maxScroll);

    view.scrollVerticallyBy (-100000);
    REQUIRE (view.verticalOffset() == 0);
}

TEST_CASE ("arrangement vertical scroll is zero when tracks fit")
{
    juce::ScopedJuceInitialiser_GUI gui;

    ArrangementModel model;
    REQUIRE (model.addTrack ("a", "A"));
    REQUIRE (model.addTrack ("b", "B"));

    ArrangementView view (model);
    view.setBounds (0, 0, 800, 400);

    REQUIRE (view.maxVerticalScroll() == 0);

    view.scrollVerticallyBy (200);
    REQUIRE (view.verticalOffset() == 0);
}

TEST_CASE ("custom views accept keyboard focus")
{
    juce::ScopedJuceInitialiser_GUI gui;

    MainComponent component;

    for (const auto& title : { "Arrangement timeline", "Session clip launcher", "Mixer",
                               "Step sequencer", "Piano roll" })
    {
        auto* view = findChildWithTitle (component, title);
        INFO ("view: " << title);
        REQUIRE (view != nullptr);
        REQUIRE (view->getWantsKeyboardFocus());
        REQUIRE (view->getDescription().isNotEmpty());
    }
}

TEST_CASE ("transport controls expose accessibility descriptions")
{
    juce::ScopedJuceInitialiser_GUI gui;

    MainComponent component;

    auto* playButton = findTextButton (component, "Play");
    REQUIRE (playButton != nullptr);
    REQUIRE (playButton->getDescription().isNotEmpty());
}
