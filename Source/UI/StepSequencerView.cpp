// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/StepSequencerView.h"

#include <algorithm>
#include <cmath>

#include "UI/Localisation.h"
#include "UI/Theme.h"

namespace prw {

namespace {
constexpr int labelWidth = 44;
constexpr int headerHeight = 16;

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

StepSequencerView::StepSequencerView (StepSequencerModel& model)
    : model_ (model)
{
    setWantsKeyboardFocus (true);
}

void StepSequencerView::paintOverChildren (juce::Graphics& g)
{
    if (! hasKeyboardFocus (false))
        return;

    g.setColour (Theme::accent());
    g.drawRect (getLocalBounds().reduced (1), 2);
}

void StepSequencerView::setVelocityBoundaries (const std::vector<int>& boundaries)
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

void StepSequencerView::paint (juce::Graphics& g)
{
    g.fillAll (Theme::background());

    const auto& pattern = model_.pattern();
    const auto totalSteps = pattern.getTotalSteps();

    if (totalSteps <= 0)
        return;

    const auto rows = model_.numRows();
    const auto cellWidth = juce::jmax (1, (getWidth() - labelWidth) / totalSteps);
    const auto rowHeight = juce::jmax (4, (getHeight() - headerHeight) / rows);

    g.setFont (10.0f);

    for (int row = 0; row < rows; ++row)
    {
        const auto drum = model_.rowDrum (row);
        const auto y = headerHeight + row * rowHeight;

        g.setColour (Theme::textDim());
        g.drawText (DrumKitMap::nameFor (drum), 2, y, labelWidth - 4, rowHeight,
                    juce::Justification::centredLeft);

        for (int step = 0; step < totalSteps; ++step)
        {
            const juce::Rectangle<int> cell (labelWidth + step * cellWidth, y, cellWidth, rowHeight);

            g.setColour (Theme::panel().withAlpha (0.2f));
            g.fillRect (cell.reduced (1));

            if (model_.isStepOn (step, drum))
            {
                const auto velocity = model_.stepVelocity (step, drum);
                const auto probability = model_.stepProbability (step, drum);
                const auto numLayers = static_cast<int> (velocityBoundaries_.size()) + 1;
                const auto midiVelocity = juce::jlimit (
                    0, 127, static_cast<int> (std::lround (velocity * 127.0f)));
                const auto layer = layerForVelocity (velocityBoundaries_, midiVelocity);

                g.setColour (Theme::accent().withAlpha (0.3f + 0.7f * velocity));
                g.fillRect (cell.reduced (2));

                g.setColour (layerColour (layer, numLayers));
                g.fillRect (cell.getX() + 2, cell.getY() + 2,
                            juce::jmax (0, cell.getWidth() - 4), 2);

                g.setColour (Theme::textDim());
                g.fillRect (cell.getX() + 2, cell.getBottom() - 3,
                            static_cast<int> ((cell.getWidth() - 4) * probability), 2);
            }
        }
    }

    g.setColour (Theme::textDim());
    g.setFont (11.0f);
    g.drawText (tr ("Layers: ") + juce::String (static_cast<int> (velocityBoundaries_.size()) + 1),
                4, 1, juce::jmax (0, getWidth() - 8), headerHeight - 2,
                juce::Justification::centredLeft);
    g.drawText (model_.swingLabel(), 4, 1, juce::jmax (0, getWidth() - 8), headerHeight - 2,
                juce::Justification::centredRight);
}

void StepSequencerView::mouseDown (const juce::MouseEvent& event)
{
    const auto totalSteps = model_.pattern().getTotalSteps();

    if (totalSteps <= 0)
        return;

    const auto position = event.getPosition();

    if (position.y < headerHeight || position.x < labelWidth)
        return;

    const auto rows = model_.numRows();
    const auto cellWidth = juce::jmax (1, (getWidth() - labelWidth) / totalSteps);
    const auto rowHeight = juce::jmax (4, (getHeight() - headerHeight) / rows);

    const auto step = (position.x - labelWidth) / cellWidth;
    const auto row = (position.y - headerHeight) / rowHeight;

    if (step < 0 || step >= totalSteps || row < 0 || row >= rows)
        return;

    const auto drum = model_.rowDrum (row);

    if (event.mods.isRightButtonDown() && event.mods.isShiftDown())
    {
        const auto current = model_.stepProbability (step, drum);
        const auto next = current >= 0.99f ? 0.25f : juce::jmin (1.0f, current + 0.25f);
        model_.setStepProbability (step, drum, next);
    }
    else if (event.mods.isRightButtonDown())
    {
        const auto current = model_.stepVelocity (step, drum);
        const auto next = current >= 0.99f ? 0.3f : juce::jmin (1.0f, current + 0.2f);
        model_.setStepVelocity (step, drum, next);
    }
    else
    {
        model_.toggleStep (step, drum);
    }

    repaint();

    if (onChanged)
        onChanged();
}

} // namespace prw
