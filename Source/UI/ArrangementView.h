// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <functional>
#include <set>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "Session/ArrangementModel.h"
namespace prw {

class PianoRollModel;

class ArrangementView : public juce::Component, private juce::ScrollBar::Listener
{
public:
    explicit ArrangementView (ArrangementModel& model);
    ~ArrangementView() override;

    std::function<void()> onChanged;
    std::function<const PianoRollModel* (int trackIndex)> pitchData;
    std::function<void (const juce::String& trackId)> onTrackRenameRequested;
    std::function<bool (const juce::String& trackId)> isTrackMuted;
    std::function<bool (const juce::String& trackId)> isTrackSoloed;
    std::function<bool (int trackIndex)> isTrackArmed;
    std::function<void (const juce::String& trackId)> onToggleMute;
    std::function<void (const juce::String& trackId)> onToggleSolo;
    std::function<void (int trackIndex)> onToggleArm;
    std::function<void (int trackIndex)> onOpenInstrument;
    std::function<void (int from, int to)> onMoveTrack;

    /** Vertical playhead position in beats; negative hides it. */
    void setPlayheadBeat (double beat);

    /** Sets the bar length in quarter-note beats used to draw the ruler. */
    void setBeatsPerBar (double beatsPerBar);
    double beatsPerBar() const;

    void zoomIn();
    void zoomOut();
    void resetZoom();

    void setFollowPlayhead (bool follow);
    bool followPlayhead() const;
    void setNotePreviewInClips (bool enabled);
    bool notePreviewInClips() const;
    void setTrackPitchRuler (bool enabled);
    bool trackPitchRuler() const;
    void scrollByBeats (double delta);
    void ensurePlayheadVisible (double beat);

    void scrollVerticallyBy (int delta);
    int verticalOffset() const;
    int maxVerticalScroll() const;

    /** Leftmost visible beat of the timeline. */
    double viewStartBeat() const;
    /** True after a manual scroll/pan until auto-follow resumes at the right edge. */
    bool isManualScrollHeld() const;

    juce::StringArray collapsedGroups() const;
    void setCollapsedGroups (const juce::StringArray& groups);

    std::vector<int> selectedTrackIndices() const;

    void paint (juce::Graphics& g) override;
    void paintOverChildren (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& event) override;
    void mouseDoubleClick (const juce::MouseEvent& event) override;
    void mouseDrag (const juce::MouseEvent& event) override;
    void mouseUp (const juce::MouseEvent& event) override;
    void mouseWheelMove (const juce::MouseEvent& event,
                         const juce::MouseWheelDetails& wheel) override;

private:
    juce::Rectangle<int> clipBounds (int visibleTrackIndex, const ArrangementClip& clip) const;
    juce::Rectangle<int> headerButtonBounds (int visibleTrackIndex, int buttonIndex) const;
    int headerContentWidth() const;
    int trackIndexAtY (int y) const;
    std::vector<int> visibleTrackIndices() const;
    int visibleIndexForTrack (int actualTrackIndex) const;
    void toggleGroupCollapse (const juce::String& group);
    void applyZoom (double pixelsPerBeat);
    void updateScrollBar();
    void updateVerticalScrollBar();
    void scrollBarMoved (juce::ScrollBar* scrollBar, double newRangeStart) override;
    void paintRuler (juce::Graphics& g);
    void paintTrackHeader (juce::Graphics& g, int visibleTrackIndex, int actualTrackIndex,
                           const ArrangementTrack& track, bool isGroupFirst);

    ArrangementModel& model_;
    double beatsPerBar_ = 4.0;
    double viewStartBeat_ = 0.0;
    bool followPlayhead_ = true;
    bool manualScrollHold_ = false;
    bool notePreviewInClips_ = true;
    bool trackPitchRuler_ = true;
    juce::TextButton zoomOutButton_ { "-" };
    juce::TextButton zoomInButton_ { "+" };
    juce::TextButton zoomResetButton_ { "1:1" };
    juce::ScrollBar horizontalScrollBar_ { false };
    juce::ScrollBar verticalScrollBar_ { true };
    int verticalOffsetPixels_ = 0;
    juce::String dragClipId_;
    bool resizing_ = false;
    int dragStartX_ = 0;
    int lastDragX_ = 0;
    bool dragRecorded_ = false;
    double originalStart_ = 0.0;
    double originalLength_ = 0.0;
    bool selecting_ = false;
    juce::Point<int> selectionStart_;
    juce::Rectangle<int> selectionRect_;
    double playheadBeat_ = -1.0;
    int dragTrackIndex_ = -1;
    int dragTrackTarget_ = -1;
    juce::Point<int> headerDragStart_;
    bool headerDragActive_ = false;
    bool panning_ = false;
    int panStartX_ = 0;
    double panStartBeat_ = 0.0;
    juce::StringArray collapsedGroups_;
    std::set<int> selectedTracks_;
    int lastSelectedTrack_ = -1;
};

} // namespace prw
