// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/ArrangementView.h"

#include <cmath>

#include "UI/Localisation.h"
#include "UI/PianoRollModel.h"
#include "UI/Theme.h"

namespace prw {

namespace {
constexpr int rulerHeight = 30;
constexpr int titleHeight = 14;
constexpr int laneHeight = 40;
constexpr int headerWidth = 190;
constexpr int pitchRulerWidth = 18;
constexpr int headerButtonWidth = 20;
constexpr int headerButtonHeight = 16;
constexpr int headerButtonGap = 2;
constexpr int headerButtonCount = 4;
constexpr int headerButtonsWidth = headerButtonCount * headerButtonWidth
                                   + (headerButtonCount - 1) * headerButtonGap;
constexpr int horizontalScrollBarHeight = 14;
constexpr int verticalScrollBarWidth = 12;
constexpr double minZoom = 8.0;
constexpr double maxZoom = 240.0;

bool computePitchRange (const PianoRollModel& roll, int& minPitch, int& maxPitch)
{
    bool hasNotes = false;

    for (const auto& note : roll.notes())
    {
        minPitch = hasNotes ? juce::jmin (minPitch, note.pitch) : note.pitch;
        maxPitch = hasNotes ? juce::jmax (maxPitch, note.pitch) : note.pitch;
        hasNotes = true;
    }

    if (! hasNotes)
        return false;

    const auto padding = juce::jmax (1, (maxPitch - minPitch) / 10);
    minPitch = juce::jmax (0, minPitch - padding);
    maxPitch = juce::jmin (127, maxPitch + padding);
    return true;
}
}

ArrangementView::ArrangementView (ArrangementModel& model)
    : model_ (model)
{
    zoomOutButton_.setTooltip (tr ("Zoom out (Ctrl+wheel)"));
    zoomInButton_.setTooltip (tr ("Zoom in (Ctrl+wheel)"));
    zoomResetButton_.setTooltip (tr ("Reset timeline zoom"));
    zoomOutButton_.onClick = [this] { zoomOut(); };
    zoomInButton_.onClick = [this] { zoomIn(); };
    zoomResetButton_.onClick = [this] { resetZoom(); };
    addAndMakeVisible (zoomOutButton_);
    addAndMakeVisible (zoomInButton_);
    addAndMakeVisible (zoomResetButton_);

    horizontalScrollBar_.addListener (this);
    horizontalScrollBar_.setAutoHide (false);
    horizontalScrollBar_.setSingleStepSize (1.0);
    addAndMakeVisible (horizontalScrollBar_);

    verticalScrollBar_.addListener (this);
    verticalScrollBar_.setAutoHide (false);
    verticalScrollBar_.setSingleStepSize (laneHeight);
    addAndMakeVisible (verticalScrollBar_);

    setWantsKeyboardFocus (true);
}

ArrangementView::~ArrangementView()
{
    horizontalScrollBar_.removeListener (this);
    verticalScrollBar_.removeListener (this);
}

void ArrangementView::paintOverChildren (juce::Graphics& g)
{
    if (! hasKeyboardFocus (false))
        return;

    g.setColour (Theme::accent());
    g.drawRect (getLocalBounds().reduced (1), 2);
}

void ArrangementView::setBeatsPerBar (double beatsPerBar)
{
    if (std::isfinite (beatsPerBar) && beatsPerBar > 0.0)
    {
        beatsPerBar_ = beatsPerBar;
        repaint();
    }
}

double ArrangementView::beatsPerBar() const
{
    return beatsPerBar_;
}

void ArrangementView::applyZoom (double pixelsPerBeat)
{
    model_.setZoom (juce::jlimit (minZoom, maxZoom, pixelsPerBeat));
    updateScrollBar();
    repaint();
}

void ArrangementView::updateScrollBar()
{
    const auto visibleWidth = juce::jmax (0, getWidth() - headerWidth);
    const auto zoom = model_.getZoom();
    const auto visibleBeats = juce::jmax (1.0, static_cast<double> (visibleWidth) / zoom);
    double totalBeats = visibleBeats;

    for (const auto& clip : model_.clips())
        totalBeats = juce::jmax (totalBeats, clip.startBeat + clip.lengthBeats);

    totalBeats = juce::jmax (totalBeats, viewStartBeat_ + visibleBeats);
    totalBeats += 8.0;

    horizontalScrollBar_.setRangeLimits (0.0, totalBeats, juce::dontSendNotification);
    horizontalScrollBar_.setCurrentRange (viewStartBeat_,
                                          juce::jmin (visibleBeats, totalBeats),
                                          juce::dontSendNotification);
    horizontalScrollBar_.setSingleStepSize (juce::jmax (0.5, visibleBeats * 0.1));
    updateVerticalScrollBar();
}

void ArrangementView::scrollBarMoved (juce::ScrollBar* scrollBar, double newRangeStart)
{
    if (scrollBar == &verticalScrollBar_)
    {
        const auto next = juce::jlimit (0, maxVerticalScroll(),
                                        juce::roundToInt (newRangeStart));

        if (next == verticalOffsetPixels_)
            return;

        verticalOffsetPixels_ = next;
        repaint();
        return;
    }

    if (scrollBar != &horizontalScrollBar_)
        return;

    const auto next = juce::jmax (0.0, newRangeStart);

    if (std::abs (next - viewStartBeat_) < 1.0e-6)
        return;

    viewStartBeat_ = next;
    manualScrollHold_ = true;
    repaint();
}

void ArrangementView::zoomIn()
{
    applyZoom (model_.getZoom() * 1.25);
}

void ArrangementView::zoomOut()
{
    applyZoom (model_.getZoom() / 1.25);
}

void ArrangementView::resetZoom()
{
    applyZoom (32.0);
}

void ArrangementView::setFollowPlayhead (bool follow)
{
    followPlayhead_ = follow;

    if (follow)
        manualScrollHold_ = false;
}

bool ArrangementView::followPlayhead() const
{
    return followPlayhead_;
}

void ArrangementView::setNotePreviewInClips (bool enabled)
{
    notePreviewInClips_ = enabled;
    repaint();
}

bool ArrangementView::notePreviewInClips() const
{
    return notePreviewInClips_;
}

void ArrangementView::setTrackPitchRuler (bool enabled)
{
    trackPitchRuler_ = enabled;
    repaint();
}

bool ArrangementView::trackPitchRuler() const
{
    return trackPitchRuler_;
}

int ArrangementView::headerContentWidth() const
{
    return headerWidth - (trackPitchRuler_ ? pitchRulerWidth : 0);
}

double ArrangementView::viewStartBeat() const
{
    return viewStartBeat_;
}

bool ArrangementView::isManualScrollHeld() const
{
    return manualScrollHold_;
}

juce::StringArray ArrangementView::collapsedGroups() const
{
    return collapsedGroups_;
}

void ArrangementView::setCollapsedGroups (const juce::StringArray& groups)
{
    collapsedGroups_ = groups;
    updateScrollBar();
    repaint();
}

std::vector<int> ArrangementView::selectedTrackIndices() const
{
    return { selectedTracks_.begin(), selectedTracks_.end() };
}

void ArrangementView::scrollByBeats (double delta)
{
    const auto next = juce::jmax (0.0, viewStartBeat_ + delta);

    if (std::abs (next - viewStartBeat_) < 1.0e-6)
        return;

    viewStartBeat_ = next;
    updateScrollBar();
    manualScrollHold_ = true;
    repaint();
}

void ArrangementView::ensurePlayheadVisible (double beat)
{
    if (! followPlayhead_)
        return;

    const auto width = static_cast<double> (getWidth() - headerWidth);

    if (width <= 0.0)
        return;

    const auto visibleBeats = width / model_.getZoom();

    if (visibleBeats <= 0.0)
        return;

    const auto rightEdge = viewStartBeat_ + visibleBeats;

    if (beat < rightEdge)
        return;

    manualScrollHold_ = false;
    viewStartBeat_ = juce::jmax (0.0, beat - visibleBeats * 0.1);
    updateScrollBar();
    repaint();
}

int ArrangementView::verticalOffset() const
{
    return verticalOffsetPixels_;
}

int ArrangementView::maxVerticalScroll() const
{
    const auto contentHeight = static_cast<int> (visibleTrackIndices().size()) * laneHeight;
    const auto laneAreaHeight = juce::jmax (0, getHeight() - rulerHeight - horizontalScrollBarHeight);
    return juce::jmax (0, contentHeight - laneAreaHeight);
}

void ArrangementView::scrollVerticallyBy (int delta)
{
    const auto next = juce::jlimit (0, maxVerticalScroll(), verticalOffsetPixels_ + delta);

    if (next == verticalOffsetPixels_)
        return;

    verticalOffsetPixels_ = next;
    updateVerticalScrollBar();
    repaint();
}

void ArrangementView::updateVerticalScrollBar()
{
    const auto contentHeight = static_cast<int> (visibleTrackIndices().size()) * laneHeight;
    const auto laneAreaHeight = juce::jmax (0, getHeight() - rulerHeight - horizontalScrollBarHeight);
    const auto totalHeight = juce::jmax (1, juce::jmax (contentHeight, laneAreaHeight));

    verticalOffsetPixels_ = juce::jlimit (0, juce::jmax (0, contentHeight - laneAreaHeight),
                                          verticalOffsetPixels_);

    verticalScrollBar_.setRangeLimits (0.0, static_cast<double> (totalHeight),
                                       juce::dontSendNotification);
    verticalScrollBar_.setCurrentRange (static_cast<double> (verticalOffsetPixels_),
                                        static_cast<double> (juce::jmax (1, laneAreaHeight)),
                                        juce::dontSendNotification);
    verticalScrollBar_.setVisible (contentHeight > laneAreaHeight);
}

void ArrangementView::resized()
{
    auto ruler = getLocalBounds().removeFromTop (rulerHeight);
    auto buttons = ruler.removeFromRight (116).removeFromTop (titleHeight);

    zoomResetButton_.setBounds (buttons.removeFromRight (40).reduced (1));
    zoomInButton_.setBounds (buttons.removeFromRight (32).reduced (1));
    zoomOutButton_.setBounds (buttons.removeFromRight (32).reduced (1));

    auto scrollArea = getLocalBounds().removeFromBottom (horizontalScrollBarHeight);
    horizontalScrollBar_.setBounds (scrollArea.withTrimmedLeft (headerWidth).reduced (2, 1));

    verticalScrollBar_.setBounds (getWidth() - verticalScrollBarWidth, rulerHeight,
                                  verticalScrollBarWidth,
                                  juce::jmax (0, getHeight() - rulerHeight
                                                 - horizontalScrollBarHeight));

    updateScrollBar();
}

void ArrangementView::paintRuler (juce::Graphics& g)
{
    const auto barWidth = beatsPerBar_ * model_.getZoom();

    if (barWidth < 2.0)
        return;

    auto stepBars = 1;

    while (barWidth * stepBars < 44.0)
        stepBars *= 2;

    const auto beatWidth = barWidth / beatsPerBar_;
    const auto tickTop = static_cast<float> (titleHeight);
    const auto tickBottom = static_cast<float> (getHeight());

    const auto firstBar = static_cast<int> (std::floor (viewStartBeat_ / beatsPerBar_));

    for (int bar = juce::jmax (0, firstBar); ; ++bar)
    {
        const auto x = static_cast<float> (headerWidth
            + (bar * beatsPerBar_ - viewStartBeat_) * model_.getZoom());

        if (x > static_cast<float> (getWidth()))
            break;

        if (x >= static_cast<float> (headerWidth) && bar % stepBars == 0)
        {
            g.setColour (Theme::textDim().withAlpha (0.28f));
            g.drawVerticalLine (juce::roundToInt (x), tickTop, tickBottom);

            g.setColour (Theme::textDim());
            g.setFont (10.0f);
            g.drawText (juce::String (bar + 1),
                        juce::roundToInt (x) + 3, titleHeight,
                        40, rulerHeight - titleHeight,
                        juce::Justification::centredLeft);
        }

        if (beatWidth >= 10.0)
        {
            for (int beat = 1; beat < juce::roundToInt (beatsPerBar_); ++beat)
            {
                const auto beatX = x + static_cast<float> (beat * beatWidth);

                if (beatX > static_cast<float> (getWidth()))
                    break;

                if (beatX < static_cast<float> (headerWidth))
                    continue;

                g.setColour (Theme::textDim().withAlpha (0.10f));
                g.drawVerticalLine (juce::roundToInt (beatX), tickTop, tickBottom);
            }
        }
    }
}

void ArrangementView::mouseWheelMove (const juce::MouseEvent& event,
                                      const juce::MouseWheelDetails& wheel)
{
    if (event.mods.isCommandDown() || event.mods.isCtrlDown())
    {
        if (wheel.deltaY == 0.0f)
            return;

        const auto anchorX = static_cast<double> (
            juce::jmax (static_cast<float> (headerWidth), event.position.x));
        const auto anchorBeat = viewStartBeat_
                              + (anchorX - static_cast<double> (headerWidth)) / model_.getZoom();
        const auto factor = wheel.deltaY > 0.0f ? 1.25 : 1.0 / 1.25;
        const auto newZoom = juce::jlimit (minZoom, maxZoom, model_.getZoom() * factor);
        viewStartBeat_ = juce::jmax (0.0, anchorBeat
                                          - (anchorX - static_cast<double> (headerWidth))
                                                / newZoom);
        model_.setZoom (newZoom);
        updateScrollBar();
        repaint();
        return;
    }

    const auto horizontalWheel = std::abs (wheel.deltaX) > std::abs (wheel.deltaY);

    if (event.mods.isShiftDown() || horizontalWheel)
    {
        const auto delta = horizontalWheel ? -static_cast<double> (wheel.deltaX) * 8.0
                                           : -static_cast<double> (wheel.deltaY) * 4.0;
        scrollByBeats (delta);
        return;
    }

    if (maxVerticalScroll() > 0)
    {
        scrollVerticallyBy (juce::roundToInt (-wheel.deltaY
                                              * static_cast<float> (laneHeight) * 10.0f));
        return;
    }

    scrollByBeats (-static_cast<double> (wheel.deltaY) * 4.0);
}

void ArrangementView::setPlayheadBeat (double beat)
{
    if (std::abs (beat - playheadBeat_) < 1.0e-4)
        return;

    playheadBeat_ = beat;
    repaint();
}

juce::Rectangle<int> ArrangementView::clipBounds (int visibleTrackIndex,
                                                  const ArrangementClip& clip) const
{
    const auto x = headerWidth
                 + static_cast<int> (std::lround (
                       (clip.startBeat - viewStartBeat_) * model_.getZoom()));
    const auto width = juce::jmax (2, static_cast<int> (std::lround (model_.beatToPixel (clip.lengthBeats))));
    const auto y = rulerHeight + visibleTrackIndex * laneHeight + 6 - verticalOffsetPixels_;

    return { x, y, width, laneHeight - 12 };
}

juce::Rectangle<int> ArrangementView::headerButtonBounds (int visibleTrackIndex,
                                                          int buttonIndex) const
{
    const auto x0 = headerContentWidth() - 8 - headerButtonsWidth;
    const auto y = rulerHeight + visibleTrackIndex * laneHeight
                 + laneHeight - headerButtonHeight - 4 - verticalOffsetPixels_;

    return { x0 + buttonIndex * (headerButtonWidth + headerButtonGap), y,
             headerButtonWidth, headerButtonHeight };
}

std::vector<int> ArrangementView::visibleTrackIndices() const
{
    std::vector<int> result;
    std::set<juce::String> emittedGroups;
    const auto& tracks = model_.tracks();

    for (int index = 0; index < static_cast<int> (tracks.size()); ++index)
    {
        const auto& track = tracks[static_cast<std::size_t> (index)];
        const auto collapsed = track.group.isNotEmpty()
                            && collapsedGroups_.contains (track.group);

        if (collapsed)
        {
            if (emittedGroups.count (track.group) > 0)
                continue;

            emittedGroups.insert (track.group);
        }

        result.push_back (index);
    }

    return result;
}

int ArrangementView::visibleIndexForTrack (int actualTrackIndex) const
{
    const auto visible = visibleTrackIndices();

    for (int index = 0; index < static_cast<int> (visible.size()); ++index)
        if (visible[static_cast<std::size_t> (index)] == actualTrackIndex)
            return index;

    return -1;
}

int ArrangementView::trackIndexAtY (int y) const
{
    const auto visible = visibleTrackIndices();

    if (visible.empty())
        return -1;

    const auto relative = y - rulerHeight + verticalOffsetPixels_;

    if (relative < 0)
        return -1;

    const auto lane = juce::jlimit (0, static_cast<int> (visible.size()) - 1,
                                    relative / laneHeight);
    return visible[static_cast<std::size_t> (lane)];
}

void ArrangementView::toggleGroupCollapse (const juce::String& group)
{
    if (group.isEmpty())
        return;

    if (collapsedGroups_.contains (group))
        collapsedGroups_.removeString (group);
    else
        collapsedGroups_.addIfNotAlreadyThere (group);

    if (onChanged)
        onChanged();

    repaint();
}

void ArrangementView::paintTrackHeader (juce::Graphics& g, int visibleTrackIndex,
                                        int actualTrackIndex, const ArrangementTrack& track,
                                        bool isGroupFirst)
{
    const auto header = juce::Rectangle<int> (0, rulerHeight + visibleTrackIndex * laneHeight
                                                  - verticalOffsetPixels_,
                                              headerWidth, laneHeight);
    const auto contentWidth = headerContentWidth();
    g.setColour (Theme::panel().withAlpha (0.55f));
    g.fillRect (header);

    const auto trackColour = Theme::trackColour (track.colour, track.group);
    g.setColour (trackColour);
    g.fillRect (header.getX(), header.getY(), 4, laneHeight);

    if (selectedTracks_.count (actualTrackIndex) > 0)
    {
        g.setColour (Theme::accent().withAlpha (0.18f));
        g.fillRect (header);
        g.setColour (Theme::accent());
        g.drawRect (header, 1);
    }

    if (track.group.isNotEmpty())
    {
        const auto collapsed = collapsedGroups_.contains (track.group);
        const auto label = (isGroupFirst ? juce::String (collapsed ? "+ " : "- ") : juce::String())
                         + track.group;

        g.setColour (trackColour.brighter (0.2f));
        g.setFont (9.0f);
        g.drawText (label, 8, header.getY() + 22,
                    contentWidth - headerButtonsWidth - 16, 12,
                    juce::Justification::centredLeft);
    }

    g.setColour (Theme::text());
    g.setFont (12.0f);
    g.drawText (track.name, 8, header.getY() + 2,
                contentWidth - headerButtonsWidth - 16, 20,
                juce::Justification::centredLeft);

    const auto muted = isTrackMuted && isTrackMuted (track.id);
    const auto soloed = isTrackSoloed && isTrackSoloed (track.id);
    const auto armed = isTrackArmed && isTrackArmed (actualTrackIndex);
    const char* labels[headerButtonCount] = { "M", "S", "A", "I" };
    const bool states[headerButtonCount] = { muted, soloed, armed, false };
    const juce::Colour colours[headerButtonCount] = {
        juce::Colours::red, Theme::accent(), juce::Colours::orange, Theme::panel()
    };

    g.setFont (10.0f);

    for (int button = 0; button < headerButtonCount; ++button)
    {
        const auto bounds = headerButtonBounds (visibleTrackIndex, button);
        g.setColour (states[button] ? colours[button] : Theme::background().brighter (0.15f));
        g.fillRect (bounds);
        g.setColour (Theme::text());
        g.drawText (labels[button], bounds, juce::Justification::centred);
    }

    const auto* roll = pitchData ? pitchData (actualTrackIndex) : nullptr;

    if (trackPitchRuler_ && roll != nullptr)
    {
        int minPitch = 0;
        int maxPitch = 0;

        if (computePitchRange (*roll, minPitch, maxPitch))
        {
            const auto ruler = juce::Rectangle<int> (headerWidth - pitchRulerWidth + 1,
                                                     header.getY() + 4,
                                                     pitchRulerWidth - 4, laneHeight - 8);
            const auto rulerTop = static_cast<double> (ruler.getY());
            const auto rulerBottom = static_cast<double> (ruler.getBottom());
            const auto span = juce::jmax (1, maxPitch - minPitch);

            g.setColour (Theme::background().withAlpha (0.45f));
            g.fillRect (ruler);

            const auto noteToY = [&] (int pitch)
            {
                const auto normalised = static_cast<double> (maxPitch - pitch)
                                      / static_cast<double> (span);
                return rulerTop + normalised * (rulerBottom - rulerTop);
            };

            g.setColour (trackColour.withAlpha (0.5f));
            g.fillRect (ruler.getCentreX() - 1, juce::roundToInt (noteToY (maxPitch)), 2,
                        juce::jmax (1, juce::roundToInt (noteToY (minPitch)
                                                         - noteToY (maxPitch))));

            g.setFont (7.0f);

            for (int pitch = 0; pitch <= 127; pitch += 12)
            {
                const auto y = noteToY (pitch);

                if (y < rulerTop || y > rulerBottom)
                    continue;

                g.setColour (Theme::textDim().withAlpha (0.5f));
                g.drawHorizontalLine (juce::roundToInt (y), static_cast<float> (ruler.getX()),
                                      static_cast<float> (ruler.getRight()));

                if (pitch == 36 || pitch == 60 || pitch == 84)
                {
                    g.setColour (Theme::textDim());
                    g.drawText ("C" + juce::String (pitch / 12 - 1),
                                ruler.getX(), juce::roundToInt (y) - 6,
                                ruler.getWidth(), 12, juce::Justification::centredRight);
                }
            }
        }
    }

    g.setColour (Theme::textDim().withAlpha (0.35f));
    g.drawVerticalLine (headerWidth - 1, static_cast<float> (rulerHeight),
                        static_cast<float> (getHeight()));
}

void ArrangementView::paint (juce::Graphics& g)
{
    g.fillAll (Theme::background());
    updateVerticalScrollBar();
    paintRuler (g);

    g.setColour (Theme::textDim());
    g.setFont (12.0f);
    g.drawText (tr ("Arrangement"), 8, 0, juce::jmax (0, getWidth() - 20), titleHeight,
                juce::Justification::centredLeft);

    g.setFont (10.0f);
    g.setColour (Theme::textDim().withAlpha (0.75f));
    g.drawText (tr ("Timeline markers only - sound comes from Piano / Session / Steps"),
                8, 0, juce::jmax (0, getWidth() - 140), titleHeight,
                juce::Justification::centredRight);

    {
    juce::Graphics::ScopedSaveState laneClip (g);
    g.reduceClipRegion (juce::Rectangle<int> (
        0, rulerHeight, getWidth(),
        juce::jmax (0, getHeight() - rulerHeight - horizontalScrollBarHeight)));

    int y = rulerHeight;
    const auto visible = visibleTrackIndices();
    const auto& tracks = model_.tracks();
    std::set<juce::String> seenGroups;

    for (int visibleIndex = 0; visibleIndex < static_cast<int> (visible.size()); ++visibleIndex)
    {
        y = rulerHeight + visibleIndex * laneHeight - verticalOffsetPixels_;

        const auto actualIndex = visible[static_cast<std::size_t> (visibleIndex)];
        const auto& track = tracks[static_cast<std::size_t> (actualIndex)];
        const auto isGroupFirst = track.group.isNotEmpty()
                               && seenGroups.insert (track.group).second;
        const juce::Rectangle<int> lane (0, y, getWidth(), laneHeight);
        g.setColour (Theme::panel().withAlpha (0.35f));
        g.fillRect (lane);
        paintTrackHeader (g, visibleIndex, actualIndex, track, isGroupFirst);

        const auto* roll = pitchData ? pitchData (actualIndex) : nullptr;
        int minPitch = 0;
        int maxPitch = 0;
        const auto hasPitch = roll != nullptr && computePitchRange (*roll, minPitch, maxPitch);
        const auto pitchSpan = juce::jmax (1, maxPitch - minPitch);
        const auto laneTop = static_cast<double> (y + 6);
        const auto laneBottom = static_cast<double> (y + laneHeight - 6);
        const auto pitchToLaneY = [laneTop, laneBottom, maxPitch, pitchSpan] (int pitch)
        {
            const auto normalised = static_cast<double> (maxPitch - pitch)
                                  / static_cast<double> (pitchSpan);
            return laneTop + normalised * (laneBottom - laneTop);
        };

        if (notePreviewInClips_ && hasPitch)
        {
            g.setColour (Theme::textDim().withAlpha (0.08f));

            for (int pitch = (minPitch / 12) * 12; pitch <= maxPitch; pitch += 12)
            {
                if (pitch < minPitch)
                    continue;

                g.drawHorizontalLine (juce::roundToInt (pitchToLaneY (pitch)),
                                      static_cast<float> (headerWidth),
                                      static_cast<float> (getWidth()));
            }
        }

        {
            juce::Graphics::ScopedSaveState clipState (g);
            g.reduceClipRegion (juce::Rectangle<int> (
                headerWidth, y, juce::jmax (0, getWidth() - headerWidth), laneHeight));
            const auto clipColour = Theme::trackColour (track.colour, track.group);

            for (const auto& clip : model_.clipsOnTrack (track.id))
            {
                const auto bounds = clipBounds (visibleIndex, clip);
                const auto drawNotes = notePreviewInClips_ && hasPitch;

                g.setColour (drawNotes ? clipColour.withMultipliedBrightness (0.55f)
                                       : clipColour);
                g.fillRect (bounds);

                if (drawNotes)
                {
                    juce::Graphics::ScopedSaveState noteState (g);
                    g.reduceClipRegion (bounds);
                    const auto zoom = model_.getZoom();
                    const auto noteHeight = juce::jmax (2, juce::roundToInt (
                        (laneBottom - laneTop) / static_cast<double> (pitchSpan + 1)));

                    for (const auto& note : roll->notes())
                    {
                        const auto noteStart = juce::jmax (note.startBeat, clip.startBeat);
                        const auto noteEnd = juce::jmin (
                            note.startBeat + note.lengthBeats, clip.startBeat + clip.lengthBeats);

                        if (noteEnd <= noteStart)
                            continue;

                        const auto x0 = bounds.getX() + juce::roundToInt (
                            (noteStart - clip.startBeat) * zoom);
                        const auto x1 = bounds.getX() + juce::roundToInt (
                            (noteEnd - clip.startBeat) * zoom);
                        const auto velocity = juce::jlimit (0.0f, 1.0f, note.velocity / 127.0f);
                        const auto centre = pitchToLaneY (note.pitch);

                        g.setColour (clipColour.brighter (0.35f)
                                         .withMultipliedBrightness (0.75f + 0.5f * velocity)
                                         .withAlpha (0.9f));
                        g.fillRect (x0, juce::roundToInt (centre - noteHeight * 0.5),
                                    juce::jmax (1, x1 - x0), noteHeight);
                    }
                }
                else if (notePreviewInClips_ && ! hasPitch && bounds.getWidth() > 60
                         && bounds.getHeight() >= 14)
                {
                    g.setColour (Theme::contrastingText (clipColour).withAlpha (0.6f));
                    g.setFont (9.0f);
                    g.drawText (tr ("no pitch data"), bounds.reduced (4, 0),
                                juce::Justification::centred);
                }

                if (clip.fadeInBeats > 0.0)
                {
                    const auto fadeWidth = static_cast<float> (model_.beatToPixel (clip.fadeInBeats));
                    juce::Path path;
                    path.addTriangle (static_cast<float> (bounds.getX()), static_cast<float> (bounds.getY()),
                                      static_cast<float> (bounds.getX()) + fadeWidth, static_cast<float> (bounds.getY()),
                                      static_cast<float> (bounds.getX()), static_cast<float> (bounds.getBottom()));
                    g.setColour (Theme::background().withAlpha (0.45f));
                    g.fillPath (path);
                }

                if (clip.fadeOutBeats > 0.0)
                {
                    const auto fadeWidth = static_cast<float> (model_.beatToPixel (clip.fadeOutBeats));
                    juce::Path path;
                    path.addTriangle (static_cast<float> (bounds.getRight()), static_cast<float> (bounds.getY()),
                                      static_cast<float> (bounds.getRight()) - fadeWidth, static_cast<float> (bounds.getY()),
                                      static_cast<float> (bounds.getRight()), static_cast<float> (bounds.getBottom()));
                    g.setColour (Theme::background().withAlpha (0.45f));
                    g.fillPath (path);
                }

                if (model_.isClipSelected (clip.id))
                {
                    g.setColour (juce::Colours::white);
                    g.drawRect (bounds, 1);
                }

                if (clip.loop)
                {
                    g.setColour (Theme::background());
                    g.fillEllipse (static_cast<float> (bounds.getRight() - 8),
                                   static_cast<float> (bounds.getY() + 3), 4.0f, 4.0f);
                }
            }
        }
    }

    if (headerDragActive_ && dragTrackTarget_ >= 0)
    {
        const auto sourceVisible = visibleIndexForTrack (dragTrackIndex_);
        const auto targetVisible = visibleIndexForTrack (dragTrackTarget_);

        if (sourceVisible >= 0)
        {
            g.setColour (Theme::accent().withAlpha (0.14f));
            g.fillRect (0, rulerHeight + sourceVisible * laneHeight - verticalOffsetPixels_,
                        headerWidth, laneHeight);
        }

        if (targetVisible >= 0)
        {
            g.setColour (Theme::accent());
            g.fillRect (0, rulerHeight + targetVisible * laneHeight - verticalOffsetPixels_,
                        getWidth(), 2);
        }
    }

    if (selecting_ && ! selectionRect_.isEmpty())
    {
        g.setColour (Theme::accent().withAlpha (0.8f));
        g.drawRect (selectionRect_, 1);
        g.setColour (Theme::accent().withAlpha (0.12f));
        g.fillRect (selectionRect_);
    }
    }

    if (playheadBeat_ >= 0.0)
    {
        const auto x = headerWidth
                     + juce::roundToInt ((playheadBeat_ - viewStartBeat_) * model_.getZoom());

        if (x >= headerWidth && x <= getWidth())
        {
            g.setColour (juce::Colours::orange.withAlpha (0.9f));
            g.drawVerticalLine (x, static_cast<float> (titleHeight),
                                static_cast<float> (getHeight()));
        }
    }
}

void ArrangementView::mouseDown (const juce::MouseEvent& event)
{
    const auto position = event.getPosition();

    if (event.mods.isMiddleButtonDown() && position.x >= headerWidth)
    {
        panning_ = true;
        panStartX_ = position.x;
        panStartBeat_ = viewStartBeat_;
        return;
    }

    if (position.x < headerWidth && position.y >= rulerHeight
        && position.y < getHeight() - horizontalScrollBarHeight)
    {
        const auto trackIndex = trackIndexAtY (position.y);
        const auto visible = visibleTrackIndices();
        const auto visibleIndex = juce::jlimit (
            0, juce::jmax (0, static_cast<int> (visible.size()) - 1),
            (position.y - rulerHeight + verticalOffsetPixels_) / laneHeight);
        const auto& tracks = model_.tracks();

        if (trackIndex >= 0 && trackIndex < static_cast<int> (tracks.size()))
        {
            const auto& track = tracks[static_cast<std::size_t> (trackIndex)];
            bool handled = false;

            if (headerButtonBounds (visibleIndex, 0).contains (position))
            {
                if (onToggleMute)
                    onToggleMute (track.id);

                handled = true;
            }
            else if (headerButtonBounds (visibleIndex, 1).contains (position))
            {
                if (onToggleSolo)
                    onToggleSolo (track.id);

                handled = true;
            }
            else if (headerButtonBounds (visibleIndex, 2).contains (position))
            {
                if (onToggleArm)
                    onToggleArm (trackIndex);

                handled = true;
            }
            else if (headerButtonBounds (visibleIndex, 3).contains (position))
            {
                if (onOpenInstrument)
                    onOpenInstrument (trackIndex);

                handled = true;
            }

            if (handled)
            {
                repaint();
                return;
            }

            const juce::Rectangle<int> groupLabel (
                8, rulerHeight + visibleIndex * laneHeight + 22 - verticalOffsetPixels_,
                headerWidth - headerButtonsWidth - 16, 12);

            if (track.group.isNotEmpty() && groupLabel.contains (position))
            {
                toggleGroupCollapse (track.group);
                return;
            }

            if (event.mods.isCommandDown())
            {
                if (selectedTracks_.count (trackIndex) > 0)
                    selectedTracks_.erase (trackIndex);
                else
                    selectedTracks_.insert (trackIndex);

                lastSelectedTrack_ = trackIndex;
                repaint();
                return;
            }

            if (event.mods.isShiftDown() && lastSelectedTrack_ >= 0)
            {
                const auto first = juce::jmin (lastSelectedTrack_, trackIndex);
                const auto last = juce::jmax (lastSelectedTrack_, trackIndex);

                for (int i = first; i <= last; ++i)
                    selectedTracks_.insert (i);

                lastSelectedTrack_ = trackIndex;
                repaint();
                return;
            }

            selectedTracks_.clear();
            selectedTracks_.insert (trackIndex);
            lastSelectedTrack_ = trackIndex;
            repaint();

            dragTrackIndex_ = trackIndex;
            dragTrackTarget_ = trackIndex;
            headerDragStart_ = position;
            headerDragActive_ = false;
        }

        return;
    }

    const auto visible = visibleTrackIndices();
    const auto& tracks = model_.tracks();

    for (int visibleIndex = 0; visibleIndex < static_cast<int> (visible.size()); ++visibleIndex)
    {
        const auto& track = tracks[static_cast<std::size_t> (
            visible[static_cast<std::size_t> (visibleIndex)])];

        for (const auto& clip : model_.clipsOnTrack (track.id))
        {
            const auto bounds = clipBounds (visibleIndex, clip);

            if (bounds.contains (position))
            {
                if (event.mods.isRightButtonDown())
                {
                    model_.setClipLoop (clip.id, ! clip.loop);

                    if (onChanged)
                        onChanged();

                    repaint();
                    return;
                }

                if (event.mods.isCommandDown())
                {
                    model_.toggleClipSelection (clip.id);
                    repaint();
                    return;
                }

                if (! model_.isClipSelected (clip.id))
                    model_.setSelectedClip (clip.id);

                dragClipId_ = clip.id;
                dragStartX_ = position.x;
                lastDragX_ = position.x;
                dragRecorded_ = false;
                originalStart_ = clip.startBeat;
                originalLength_ = clip.lengthBeats;
                resizing_ = position.x >= bounds.getRight() - 6;
                repaint();
                return;
            }
        }
    }

    selecting_ = true;
    selectionStart_ = { juce::jmax (headerWidth, position.x), position.y };
    selectionRect_ = {};
    model_.clearSelection();
    repaint();
}

void ArrangementView::mouseDoubleClick (const juce::MouseEvent& event)
{
    if (! onTrackRenameRequested)
        return;

    const auto position = event.getPosition();

    if (position.x >= headerWidth - headerButtonsWidth - 8 || position.y < rulerHeight)
        return;

    const auto trackIndex = trackIndexAtY (position.y);
    const auto& tracks = model_.tracks();

    if (trackIndex >= 0 && trackIndex < static_cast<int> (tracks.size()))
        onTrackRenameRequested (tracks[static_cast<std::size_t> (trackIndex)].id);
}

void ArrangementView::mouseDrag (const juce::MouseEvent& event)
{
    const auto position = event.getPosition();

    if (panning_)
    {
        const auto deltaBeats = (position.x - panStartX_) / model_.getZoom();
        viewStartBeat_ = juce::jmax (0.0, panStartBeat_ - deltaBeats);
        manualScrollHold_ = true;
        repaint();
        return;
    }

    if (dragTrackIndex_ >= 0)
    {
        if (! headerDragActive_ && std::abs (position.y - headerDragStart_.y) >= 4)
            headerDragActive_ = true;

        if (headerDragActive_)
        {
            dragTrackTarget_ = trackIndexAtY (position.y);
            repaint();
        }

        return;
    }

    if (selecting_)
    {
        const auto left = juce::jmax (headerWidth, juce::jmin (selectionStart_.x, position.x));
        const auto right = juce::jmax (left, juce::jmax (selectionStart_.x, position.x));
        const auto top = juce::jmin (selectionStart_.y, position.y);
        const auto bottom = juce::jmax (selectionStart_.y, position.y);
        selectionRect_ = { left, top, right - left, bottom - top };

        std::vector<juce::String> ids;
        const auto visible = visibleTrackIndices();
        const auto& tracks = model_.tracks();

        for (int visibleIndex = 0; visibleIndex < static_cast<int> (visible.size());
             ++visibleIndex)
        {
            const auto& track = tracks[static_cast<std::size_t> (
                visible[static_cast<std::size_t> (visibleIndex)])];

            for (const auto& clip : model_.clipsOnTrack (track.id))
                if (clipBounds (visibleIndex, clip).intersects (selectionRect_))
                    ids.push_back (clip.id);
        }

        model_.setSelectedClips (ids);
        repaint();
        return;
    }

    if (dragClipId_.isEmpty())
        return;

    const auto snap = [] (double beats)
    {
        return std::round (beats * 4.0) / 4.0;
    };

    if (resizing_)
    {
        const auto deltaBeats = (position.x - dragStartX_) / model_.getZoom();
        model_.resizeClip (dragClipId_, snap (originalLength_ + deltaBeats));
    }
    else
    {
        const auto incremental = (position.x - lastDragX_) / model_.getZoom();
        model_.moveSelectedClips (incremental, ! dragRecorded_);
        dragRecorded_ = true;
        lastDragX_ = position.x;
    }

    repaint();
}

void ArrangementView::mouseUp (const juce::MouseEvent&)
{
    if (panning_)
    {
        panning_ = false;
        return;
    }

    if (dragTrackIndex_ >= 0)
    {
        const auto from = dragTrackIndex_;
        const auto to = dragTrackTarget_;
        const auto active = headerDragActive_;
        dragTrackIndex_ = -1;
        dragTrackTarget_ = -1;
        headerDragActive_ = false;

        if (active && from >= 0 && to >= 0 && from != to && onMoveTrack)
            onMoveTrack (from, to);

        repaint();
        return;
    }

    const auto editedClip = dragClipId_.isNotEmpty();
    selecting_ = false;
    selectionRect_ = {};
    dragClipId_.clear();
    resizing_ = false;
    dragRecorded_ = false;

    if (editedClip && onChanged)
        onChanged();

    updateScrollBar();
    repaint();
}

} // namespace prw
