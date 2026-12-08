// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/PianoRoll.h"

#include <algorithm>
#include <cmath>

#include "UI/Theme.h"

namespace prw {

namespace {
constexpr int keyboardWidth = 30;
constexpr int lowPitch = 36;
constexpr int highPitch = 84;
constexpr int velocityLaneHeight = 28;

bool isBlackKey (int pitch)
{
    switch (pitch % 12)
    {
        case 1:
        case 3:
        case 6:
        case 8:
        case 10:
            return true;
        default:
            return false;
    }
}

int layerForVelocity (const std::vector<int>& boundaries, int velocity)
{
    for (std::size_t index = 0; index < boundaries.size(); ++index)
        if (velocity <= boundaries[index])
            return static_cast<int> (index);

    return static_cast<int> (boundaries.size());
}

juce::Colour layerColour (int layer, int numLayers)
{
    const auto t = numLayers > 1 ? static_cast<float> (layer) / (numLayers - 1) : 0.0f;
    return juce::Colour::fromHSL (0.08f + 0.5f * t, 0.72f, 0.55f, 1.0f);
}
}

PianoRollView::PianoRollView (PianoRollModel& model)
    : model_ (model)
{
    setWantsKeyboardFocus (true);
}

void PianoRollView::paintOverChildren (juce::Graphics& g)
{
    if (! hasKeyboardFocus (false))
        return;

    g.setColour (Theme::accent());
    g.drawRect (getLocalBounds().reduced (1), 2);
}

int PianoRollView::velocityLaneTop() const
{
    return juce::jmax (0, getHeight() - velocityLaneHeight);
}

void PianoRollView::setVelocityBoundaries (const std::vector<int>& boundaries)
{
    velocityBoundaries_.clear();

    for (const auto boundary : boundaries)
        if (boundary >= 0 && boundary <= 127)
            velocityBoundaries_.push_back (boundary);

    std::sort (velocityBoundaries_.begin(), velocityBoundaries_.end());
    velocityBoundaries_.erase (std::unique (velocityBoundaries_.begin(), velocityBoundaries_.end()),
                               velocityBoundaries_.end());
    repaint();
}

double PianoRollView::rowHeight() const
{
    const auto pitchCount = highPitch - lowPitch + 1;
    return juce::jmax (2.0, static_cast<double> (velocityLaneTop()) / pitchCount);
}

void PianoRollView::paint (juce::Graphics& g)
{
    g.fillAll (Theme::background());

    const auto rowH = rowHeight();
    const auto laneTop = velocityLaneTop();

    for (int pitch = highPitch; pitch >= lowPitch; --pitch)
    {
        const auto y = (highPitch - pitch) * rowH;

        if (y > laneTop)
            break;

        g.setColour (isBlackKey (pitch) ? juce::Colour (0xff202020) : juce::Colour (0xffd8d8d8));
        g.fillRect (juce::Rectangle<float> (0.0f, static_cast<float> (y),
                                            static_cast<float> (keyboardWidth),
                                            static_cast<float> (rowH) - 0.5f));

        g.setColour (Theme::panel().withAlpha (0.12f));
        g.drawHorizontalLine (juce::roundToInt (y + rowH),
                              static_cast<float> (keyboardWidth),
                              static_cast<float> (getWidth()));
    }

    for (double beat = 0.0; ; beat += 1.0)
    {
        const auto x = keyboardWidth + beat * pixelsPerBeat_;

        if (x > getWidth())
            break;

        g.setColour (Theme::panel().withAlpha (0.12f));
        g.drawVerticalLine (juce::roundToInt (x), 0.0f, static_cast<float> (laneTop));
    }

    for (const auto& note : model_.notes())
    {
        if (note.pitch < lowPitch || note.pitch > highPitch)
            continue;

        const auto y = (highPitch - note.pitch) * rowH;

        if (y > laneTop)
            continue;

        const auto x = keyboardWidth + note.startBeat * pixelsPerBeat_;
        const auto width = juce::jmax (2.0, note.lengthBeats * pixelsPerBeat_);

        g.setColour (Theme::accent());
        g.fillRect (juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                            static_cast<float> (width),
                                            static_cast<float> (rowH) - 0.5f));
    }

    g.setColour (Theme::panel().withAlpha (0.25f));
    g.fillRect (0, laneTop, getWidth(), velocityLaneHeight);

    const auto laneBottom = laneTop + velocityLaneHeight - 2;
    const auto usableLane = juce::jmax (1, velocityLaneHeight - 4);
    const auto numLayers = static_cast<int> (velocityBoundaries_.size()) + 1;

    for (const auto boundary : velocityBoundaries_)
    {
        const auto y = laneBottom - (boundary / 127.0) * usableLane;
        g.setColour (Theme::textDim().withAlpha (0.55f));
        g.drawHorizontalLine (juce::roundToInt (y),
                              static_cast<float> (keyboardWidth),
                              static_cast<float> (getWidth()));
    }

    for (const auto& note : model_.notes())
    {
        const auto x = keyboardWidth + note.startBeat * pixelsPerBeat_;

        if (x > getWidth())
            continue;

        const auto height = static_cast<int> ((note.velocity / 127.0) * usableLane);
        const auto layer = layerForVelocity (velocityBoundaries_,
                                             juce::jlimit (0, 127, note.velocity));

        g.setColour (velocityBoundaries_.empty() ? Theme::accent()
                                                 : layerColour (layer, numLayers));
        g.fillRect (juce::roundToInt (x), laneBottom - height, 4, height);
    }

    g.setFont (9.0f);

    for (int layer = 0; layer < numLayers; ++layer)
    {
        const auto low = layer == 0 ? 0 : velocityBoundaries_[static_cast<std::size_t> (layer - 1)] + 1;
        const auto high = layer == numLayers - 1
                              ? 127
                              : velocityBoundaries_[static_cast<std::size_t> (layer)];
        const auto mid = (low + high) / 2;
        const auto y = laneBottom - (mid / 127.0) * usableLane;

        g.setColour (layerColour (layer, numLayers));
        g.drawText ("L" + juce::String (layer + 1),
                    getWidth() - 26, juce::roundToInt (y) - 6, 24, 12,
                    juce::Justification::centredRight);
    }
}

void PianoRollView::mouseDown (const juce::MouseEvent& event)
{
    const auto position = event.getPosition();

    if (position.y >= velocityLaneTop())
    {
        int nearest = -1;
        double bestDistance = 12.0;

        for (const auto& note : model_.notes())
        {
            const auto x = keyboardWidth + note.startBeat * pixelsPerBeat_;
            const auto distance = std::abs (x - position.x);

            if (distance < bestDistance)
            {
                bestDistance = distance;
                nearest = note.id;
            }
        }

        if (nearest > 0)
        {
            velocityNoteId_ = nearest;
            const auto usable = juce::jmax (1, velocityLaneHeight - 4);
            const auto velocity = static_cast<int> (
                ((velocityLaneTop() + velocityLaneHeight - 2 - position.y) / static_cast<double> (usable)) * 127.0);
            model_.setVelocity (nearest, juce::jlimit (1, 127, velocity));
            repaint();

            if (onChanged)
                onChanged();
        }

        return;
    }

    if (position.x < keyboardWidth)
        return;

    const auto rowH = rowHeight();
    const auto pitch = highPitch - static_cast<int> (position.y / rowH);
    const auto beat = (position.x - keyboardWidth) / pixelsPerBeat_;

    if (pitch < lowPitch || pitch > highPitch)
        return;

    for (const auto& note : model_.notes())
    {
        if (note.pitch != pitch)
            continue;

        const auto rightEdge = keyboardWidth + (note.startBeat + note.lengthBeats) * pixelsPerBeat_;
        const auto inside = beat >= note.startBeat && beat < note.startBeat + note.lengthBeats;

        if (! event.mods.isRightButtonDown() && std::abs (position.x - rightEdge) <= 6.0)
        {
            resizeNoteId_ = note.id;
            dragMoved_ = false;
            dragStartX_ = position.x;
            dragStartY_ = position.y;
            originalLength_ = note.lengthBeats;
            return;
        }

        if (! inside)
            continue;

        if (event.mods.isRightButtonDown())
        {
            model_.removeNote (note.id);
            repaint();

            if (onChanged)
                onChanged();
        }
        else
        {
            dragNoteId_ = note.id;
            dragMoved_ = false;
            dragStartX_ = position.x;
            dragStartY_ = position.y;
            originalPitch_ = note.pitch;
            originalStart_ = note.startBeat;
        }

        return;
    }

    if (! event.mods.isRightButtonDown())
    {
        model_.addNote (pitch, std::floor (beat), 1.0, 100);
        repaint();

        if (onChanged)
            onChanged();
    }
}

void PianoRollView::mouseDrag (const juce::MouseEvent& event)
{
    const auto position = event.getPosition();

    if (velocityNoteId_ > 0)
    {
        const auto usable = juce::jmax (1, velocityLaneHeight - 4);
        const auto velocity = static_cast<int> (
            ((velocityLaneTop() + velocityLaneHeight - 2 - position.y) / static_cast<double> (usable)) * 127.0);
        model_.setVelocity (velocityNoteId_, juce::jlimit (1, 127, velocity));
        repaint();

        if (onChanged)
            onChanged();

        return;
    }

    if (resizeNoteId_ > 0)
    {
        const auto deltaBeats = (position.x - dragStartX_) / pixelsPerBeat_;
        const auto length = juce::jmax (0.25, std::round ((originalLength_ + deltaBeats) * 4.0) / 4.0);
        model_.setLength (resizeNoteId_, length);
        dragMoved_ = true;
        repaint();

        if (onChanged)
            onChanged();

        return;
    }

    if (dragNoteId_ <= 0)
        return;

    const auto rowH = rowHeight();
    const auto deltaRows = static_cast<int> (std::lround ((position.y - dragStartY_) / rowH));
    const auto pitch = juce::jlimit (lowPitch, highPitch, originalPitch_ - deltaRows);
    const auto deltaBeats = (position.x - dragStartX_) / pixelsPerBeat_;
    const auto snapped = std::round (juce::jmax (0.0, originalStart_ + deltaBeats) * 4.0) / 4.0;

    if (deltaRows != 0 || std::abs (deltaBeats) > 1.0e-6)
        dragMoved_ = true;

    model_.moveNote (dragNoteId_, pitch, snapped);
    repaint();

    if (onChanged)
        onChanged();
}

void PianoRollView::mouseUp (const juce::MouseEvent&)
{
    if (dragNoteId_ > 0 && ! dragMoved_)
    {
        model_.removeNote (dragNoteId_);
        repaint();

        if (onChanged)
            onChanged();
    }

    dragNoteId_ = -1;
    dragMoved_ = false;
    resizeNoteId_ = -1;
    originalLength_ = 0.0;
    velocityNoteId_ = -1;
}

void PianoRollView::mouseWheelMove (const juce::MouseEvent&,
                                    const juce::MouseWheelDetails& wheel)
{
    pixelsPerBeat_ = juce::jlimit (20.0, 240.0, pixelsPerBeat_ + wheel.deltaY * 40.0);
    repaint();
}

} // namespace prw
