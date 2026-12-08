// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/SessionView.h"

#include "UI/Localisation.h"
#include "UI/Theme.h"

namespace prw {

namespace {
constexpr int legendHeight = 18;
constexpr int trackHeaderHeight = 26;
constexpr int headerHeight = legendHeight + trackHeaderHeight;
constexpr int rowHeaderWidth = 90;
constexpr int cellWidth = 104;
constexpr int cellHeight = 40;
}

SessionView::SessionView (ClipLauncher& launcher)
    : launcher_ (launcher)
{
    backButton_.setTooltip (tr ("Return to the Arrangement view"));
    backButton_.onClick = [this]
    {
        if (onBackToArrangement)
            onBackToArrangement();
    };

    stopAllButton_.setTooltip (tr ("Stop all Session clips"));
    stopAllButton_.onClick = [this]
    {
        launcher_.stopAll();
        repaint();

        if (onLauncherChanged)
            onLauncherChanged();
    };

    addAndMakeVisible (backButton_);
    addAndMakeVisible (stopAllButton_);

    setWantsKeyboardFocus (true);
}

void SessionView::paintOverChildren (juce::Graphics& g)
{
    if (! hasKeyboardFocus (false))
        return;

    g.setColour (Theme::accent());
    g.drawRect (getLocalBounds().reduced (1), 2);
}

void SessionView::resized()
{
    auto top = getLocalBounds().removeFromTop (legendHeight);
    backButton_.setBounds (top.removeFromRight (112).reduced (1));
    stopAllButton_.setBounds (top.removeFromRight (72).reduced (1));
}

juce::Rectangle<int> SessionView::sceneHeaderBounds (int scene) const
{
    return { 0, headerHeight + scene * cellHeight, rowHeaderWidth, cellHeight };
}

juce::Rectangle<int> SessionView::cellBounds (int scene, int track) const
{
    return { rowHeaderWidth + track * cellWidth,
             headerHeight + scene * cellHeight,
             cellWidth, cellHeight };
}

juce::String SessionView::hoverText() const
{
    if (hoverScene_ < 0)
        return tr ("Click a filled clip to launch/stop - empty cells are free slots - click a Scene row to launch it");

    if (hoverTrack_ < 0)
        return tr ("Scene ") + juce::String (hoverScene_ + 1) + tr (" - click to launch all clips in this scene");

    const auto label = trackLabel ? trackLabel (hoverTrack_)
                                  : tr ("Track ") + juce::String (hoverTrack_ + 1);

    if (launcher_.hasClip (hoverScene_, hoverTrack_))
        return label + tr (" | Clip: ") + launcher_.clipId (hoverScene_, hoverTrack_)
             + tr (" | Click to launch/stop");

    return label + tr (" | Empty slot - reserved for a future clip");
}

void SessionView::paint (juce::Graphics& g)
{
    g.fillAll (Theme::background());

    g.setColour (Theme::textDim());
    g.setFont (11.0f);
    g.drawText (hoverText(), 8, 0, juce::jmax (0, getWidth() - 210), legendHeight,
                juce::Justification::centredLeft);

    for (int track = 0; track < launcher_.numTracks(); ++track)
    {
        const auto header = juce::Rectangle<int> (rowHeaderWidth + track * cellWidth,
                                                  legendHeight, cellWidth, trackHeaderHeight);
        g.setColour (Theme::panel().withAlpha (0.55f));
        g.fillRect (header.reduced (1));

        const auto colour = trackColour ? trackColour (track) : Theme::accent();
        g.setColour (colour);
        g.fillRect (header.getX() + 1, header.getBottom() - 4, header.getWidth() - 2, 3);

        g.setColour (Theme::text());
        g.setFont (10.0f);
        const auto label = trackLabel ? trackLabel (track)
                                      : tr ("Track ") + juce::String (track + 1);
        g.drawText (label, header.reduced (5, 2), juce::Justification::centred, true);

        const auto group = trackGroup ? trackGroup (track) : juce::String();

        if (group.isNotEmpty())
        {
            const auto collapsed = isGroupCollapsed && isGroupCollapsed (group);
            g.setColour (colour.brighter (0.4f).withAlpha (0.9f));
            g.setFont (8.0f);
            g.drawText ((collapsed ? "[+] " : "[-] ") + group, header.getX() + 3,
                        header.getY() + 1, header.getWidth() - 6, 10,
                        juce::Justification::centredLeft);
        }
    }

    for (int scene = 0; scene < launcher_.numScenes(); ++scene)
    {
        const auto sceneHeader = sceneHeaderBounds (scene);
        g.setColour (Theme::panel().withAlpha (hoverScene_ == scene && hoverTrack_ < 0
                                                   ? 0.65f : 0.35f));
        g.fillRect (sceneHeader.reduced (1));

        g.setColour (Theme::text());
        g.setFont (10.0f);
        g.drawText (tr ("Scene ") + juce::String (scene + 1) + "  >",
                    sceneHeader.reduced (6, 2), juce::Justification::centredLeft);

        for (int track = 0; track < launcher_.numTracks(); ++track)
        {
            const auto cell = cellBounds (scene, track);
            const bool hovered = hoverScene_ == scene && hoverTrack_ == track;
            const bool hasClip = launcher_.hasClip (scene, track);
            const bool active = hasClip && launcher_.activeScene (track) == scene;
            const bool queued = hasClip && launcher_.pendingScene (track) == scene;

            g.setColour (Theme::panel().withAlpha (hovered ? 0.45f : 0.22f));
            g.fillRect (cell.reduced (2));

            if (hasClip)
            {
                const auto clipColour = trackColour ? trackColour (track) : Theme::accent();
                g.setColour (active ? clipColour : Theme::panel());
                g.fillRect (cell.reduced (5));

                if (queued && ! active)
                {
                    g.setColour (juce::Colours::yellow);
                    g.drawRect (cell.reduced (5), 1);
                }

                g.setColour (active ? Theme::contrastingText (clipColour) : Theme::text());
                g.setFont (11.0f);
                g.drawText (launcher_.clipId (scene, track), cell.reduced (8),
                            juce::Justification::centred, true);
            }
            else
            {
                g.setColour (Theme::textDim().withAlpha (0.25f));
                g.drawRect (cell.reduced (6), 1);

                g.setFont (9.0f);
                g.drawText (tr ("empty"), cell.reduced (8), juce::Justification::centred, false);
            }

            if (hovered)
            {
                g.setColour (juce::Colours::white.withAlpha (0.7f));
                g.drawRect (cell.reduced (2), 1);
            }
        }
    }
}

void SessionView::mouseDown (const juce::MouseEvent& event)
{
    const auto position = event.getPosition();

    if (position.y >= legendHeight && position.y < headerHeight
        && position.x >= rowHeaderWidth)
    {
        const auto track = (position.x - rowHeaderWidth) / cellWidth;
        const auto group = trackGroup ? trackGroup (track) : juce::String();

        if (group.isNotEmpty() && onToggleGroup)
        {
            onToggleGroup (group);
            return;
        }
    }

    if (position.y < headerHeight)
        return;

    const auto beat = transportBeat ? transportBeat() : 0.0;

    if (position.x < rowHeaderWidth)
    {
        const auto scene = (position.y - headerHeight) / cellHeight;

        if (scene >= 0 && scene < launcher_.numScenes())
            launchScene (scene);

        return;
    }

    const auto scene = (position.y - headerHeight) / cellHeight;
    const auto track = (position.x - rowHeaderWidth) / cellWidth;

    if (scene < 0 || scene >= launcher_.numScenes()
        || track < 0 || track >= launcher_.numTracks())
        return;

    if (! launcher_.hasClip (scene, track))
        return;

    if (event.mods.isAltDown())
    {
        dragScene_ = scene;
        dragTrack_ = track;
        draggingClip_ = false;
        return;
    }

    if (event.mods.isRightButtonDown())
    {
        juce::PopupMenu menu;
        menu.addItem (1, tr ("Clear Clip"));

        juce::PopupMenu follow;
        const auto currentFollow = launcher_.followAction (track).type;
        const FollowActionType followTypes[] = {
            FollowActionType::None, FollowActionType::Next, FollowActionType::Previous,
            FollowActionType::First, FollowActionType::Last, FollowActionType::Random,
            FollowActionType::Stop
        };
        const char* followNames[] = { "None", "Next", "Previous", "First", "Last",
                                      "Random", "Stop" };

        for (int i = 0; i < 7; ++i)
            follow.addItem (10 + i, tr (followNames[i]), true, currentFollow == followTypes[i]);

        menu.addSubMenu (tr ("Follow Action"), follow);

        juce::PopupMenu quantize;
        const char* quantizeNames[] = { "None", "1/16", "1/8", "1/4", "1 Bar" };

        for (int i = 0; i < 5; ++i)
            quantize.addItem (20 + i, tr (quantizeNames[i]), true,
                              static_cast<int> (launchQuantize_) == i);

        menu.addSubMenu (tr ("Launch Quantize"), quantize);

        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                            [this, scene, track] (int result)
                            {
                                if (result == 1)
                                {
                                    if (onClearClip)
                                        onClearClip (scene, track);
                                }
                                else if (result >= 10 && result <= 16)
                                {
                                    FollowAction action;
                                    action.type = static_cast<FollowActionType> (result - 10);
                                    launcher_.setFollowAction (track, action);

                                    if (onLauncherChanged)
                                        onLauncherChanged();

                                    repaint();
                                }
                                else if (result >= 20 && result <= 24)
                                {
                                    launchQuantize_ = static_cast<LaunchQuantize> (result - 20);
                                    repaint();
                                }
                            });

        return;
    }

    double scheduledBeat = 0.0;
    launcher_.scheduleLaunch (scene, track, LaunchMode::Toggle, launchQuantize_,
                              beat, scheduledBeat);
    launcher_.advanceTo (beat);
    repaint();

    if (onLauncherChanged)
        onLauncherChanged();
}

void SessionView::mouseDoubleClick (const juce::MouseEvent& event)
{
    const auto position = event.getPosition();

    if (position.y < headerHeight || position.x < rowHeaderWidth)
        return;

    const auto scene = (position.y - headerHeight) / cellHeight;
    const auto track = (position.x - rowHeaderWidth) / cellWidth;

    if (scene < 0 || scene >= launcher_.numScenes()
        || track < 0 || track >= launcher_.numTracks())
        return;

    if (! launcher_.hasClip (scene, track) && onCreateClip)
        onCreateClip (scene, track);
}

void SessionView::launchScene (int scene)
{
    const auto beat = transportBeat ? transportBeat() : 0.0;
    bool launched = false;

    for (int track = 0; track < launcher_.numTracks(); ++track)
    {
        if (! launcher_.hasClip (scene, track))
            continue;

        double scheduledBeat = 0.0;

        if (launcher_.scheduleLaunch (scene, track, LaunchMode::Trigger,
                                      launchQuantize_, beat, scheduledBeat))
            launched = true;
    }

    if (launched)
    {
        launcher_.advanceTo (beat);
        repaint();

        if (onLauncherChanged)
            onLauncherChanged();
    }
}

void SessionView::mouseDrag (const juce::MouseEvent& event)
{
    if (dragScene_ < 0 || dragTrack_ < 0)
        return;

    if (event.getDistanceFromDragStart() >= 4)
    {
        draggingClip_ = true;
        repaint();
    }
}

void SessionView::mouseUp (const juce::MouseEvent& event)
{
    if (dragScene_ < 0 || dragTrack_ < 0)
        return;

    const auto fromScene = dragScene_;
    const auto fromTrack = dragTrack_;
    const auto wasDragging = draggingClip_;
    dragScene_ = -1;
    dragTrack_ = -1;
    draggingClip_ = false;

    if (! wasDragging)
        return;

    const auto position = event.getPosition();

    if (position.y < headerHeight || position.x < rowHeaderWidth)
        return;

    const auto scene = (position.y - headerHeight) / cellHeight;
    const auto track = (position.x - rowHeaderWidth) / cellWidth;

    if (scene < 0 || scene >= launcher_.numScenes()
        || track < 0 || track >= launcher_.numTracks()
        || (scene == fromScene && track == fromTrack))
        return;

    if (onMoveClip)
        onMoveClip (fromScene, fromTrack, scene, track);
}

void SessionView::mouseMove (const juce::MouseEvent& event)
{
    const auto position = event.getPosition();
    int scene = -1;
    int track = -1;

    if (position.y >= headerHeight)
    {
        scene = (position.y - headerHeight) / cellHeight;

        if (scene < 0 || scene >= launcher_.numScenes())
            scene = -1;
        else if (position.x >= rowHeaderWidth)
        {
            track = (position.x - rowHeaderWidth) / cellWidth;

            if (track < 0 || track >= launcher_.numTracks())
                track = -1;
        }
    }

    if (scene == hoverScene_ && track == hoverTrack_)
        return;

    hoverScene_ = scene;
    hoverTrack_ = track;
    repaint();
}

void SessionView::mouseExit (const juce::MouseEvent&)
{
    if (hoverScene_ == -1 && hoverTrack_ == -1)
        return;

    hoverScene_ = -1;
    hoverTrack_ = -1;
    repaint();
}

} // namespace prw
