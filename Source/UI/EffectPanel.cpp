// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/EffectPanel.h"

#include <cmath>

#include "UI/Theme.h"

namespace prw {

namespace {

const char* effectKinds[] = { "eq", "filter", "compressor", "delay",
                              "reverb", "saturation", "tremolo" };

} // namespace

EffectPanel::EffectPanel (MixerModel& model)
    : model_ (model)
{
    addMouseListener (this, true);
    addAndMakeVisible (closeButton_);
    addAndMakeVisible (bypassButton_);
    addAndMakeVisible (kindBox_);
    addAndMakeVisible (presetBox_);
    addAndMakeVisible (addButton_);
    addAndMakeVisible (moveUpButton_);
    addAndMakeVisible (moveDownButton_);
    addAndMakeVisible (removeButton_);

    for (const auto* kind : effectKinds)
        kindBox_.addItem (kind, kindBox_.getNumItems() + 1);

    kindBox_.setSelectedId (1, juce::dontSendNotification);

    presetBox_.addItem ("Presets...", 1);
    presetBox_.addItem ("Clear Chain", 2);
    presetBox_.addItem ("Vocal", 3);
    presetBox_.addItem ("Drum Bus", 4);
    presetBox_.addItem ("Master Glue", 5);
    presetBox_.setSelectedId (1, juce::dontSendNotification);
    presetBox_.onChange = [this]
    {
        const auto id = presetBox_.getSelectedId();
        presetBox_.setSelectedId (1, juce::dontSendNotification);

        if (id > 1)
            applyEffectPreset (id);
    };

    closeButton_.onClick = [this] { close(); };
    bypassButton_.setClickingTogglesState (true);
    bypassButton_.onClick = [this]
    {
        const auto bypassed = bypassButton_.getToggleState();

        if (showingMaster_)
            model_.setMasterEffectsBypassed (bypassed);
        else if (showingAux_)
            model_.setAuxReturnEffectsBypassed (auxIndex_, bypassed);
        else
            model_.setEffectsBypassed (channelId_, bypassed);

        if (onChanged)
            onChanged();
    };
    addButton_.onClick = [this] { addEffect(); };
    moveUpButton_.onClick = [this] { moveSelected (-1); };
    moveDownButton_.onClick = [this] { moveSelected (1); };
    removeButton_.onClick = [this] { removeSelected(); };
}

const std::vector<EffectSetting>* EffectPanel::effectsPtr() const
{
    if (showingMaster_)
        return &model_.masterEffects();

    if (showingAux_)
    {
        if (auxIndex_ < 0 || auxIndex_ >= MixerModel::numAuxReturns)
            return nullptr;

        return &model_.auxReturns()[static_cast<std::size_t> (auxIndex_)].effects;
    }

    const auto* channel = model_.findChannel (channelId_);
    return channel != nullptr ? &channel->effects : nullptr;
}

EffectSetting* EffectPanel::effectAt (int index)
{
    if (showingMaster_)
    {
        auto& effects = model_.masterEffects();

        if (index < 0 || index >= static_cast<int> (effects.size()))
            return nullptr;

        return &effects[static_cast<std::size_t> (index)];
    }

    if (showingAux_)
    {
        if (auxIndex_ < 0 || auxIndex_ >= MixerModel::numAuxReturns)
            return nullptr;

        auto& effects = model_.auxReturn (auxIndex_).effects;

        if (index < 0 || index >= static_cast<int> (effects.size()))
            return nullptr;

        return &effects[static_cast<std::size_t> (index)];
    }

    auto* channel = model_.findChannel (channelId_);

    if (channel == nullptr || index < 0 || index >= static_cast<int> (channel->effects.size()))
        return nullptr;

    return &channel->effects[static_cast<std::size_t> (index)];
}

void EffectPanel::showChannel (const juce::String& channelId)
{
    showingAux_ = false;
    showingMaster_ = false;
    channelId_ = channelId;
    auxIndex_ = -1;
    selectedEffect_ = 0;
    open_ = true;
    rebuildControls();
    setVisible (true);
}

void EffectPanel::showAuxReturn (int index)
{
    if (index < 0 || index >= MixerModel::numAuxReturns)
        return;

    showingAux_ = true;
    showingMaster_ = false;
    channelId_.clear();
    auxIndex_ = index;
    selectedEffect_ = 0;
    open_ = true;
    rebuildControls();
    setVisible (true);
}

void EffectPanel::showMaster()
{
    showingAux_ = false;
    showingMaster_ = true;
    channelId_.clear();
    auxIndex_ = -1;
    selectedEffect_ = 0;
    open_ = true;
    rebuildControls();
    setVisible (true);
}

void EffectPanel::close()
{
    open_ = false;
    setVisible (false);

    if (onClosed)
        onClosed();
}

int EffectPanel::getNumParameterControls() const
{
    return controls_.size();
}

void EffectPanel::selectEffect (int index)
{
    const auto* effects = effectsPtr();

    if (effects == nullptr || index < 0 || index >= static_cast<int> (effects->size()))
        return;

    selectedEffect_ = index;

    for (int i = 0; i < effectButtons_.size(); ++i)
        effectButtons_[i]->setToggleState (i == selectedEffect_, juce::dontSendNotification);

    rebuildParameterControls();
    repaint();
}

void EffectPanel::addEffect()
{
    auto* effects = const_cast<std::vector<EffectSetting>*> (effectsPtr());

    if (effects == nullptr)
        return;

    const auto kind = kindBox_.getText().trim().toLowerCase();

    if (kind.isEmpty())
        return;

    if (showingMaster_)
        model_.addMasterEffect (kind);
    else if (showingAux_)
        model_.addAuxReturnEffect (auxIndex_, kind);
    else
        model_.addEffect (channelId_, kind);

    selectedEffect_ = static_cast<int> (effects->size()) - 1;
    rebuildControls();
    repaint();

    if (onChanged)
        onChanged();
}

void EffectPanel::applyEffectPreset (int presetIndex)
{
    if (presetIndex <= 1)
        return;

    if (showingMaster_)
    {
        while (! model_.masterEffects().empty())
            model_.removeMasterEffect (0);
    }
    else if (showingAux_)
    {
        while (auxIndex_ >= 0 && auxIndex_ < MixerModel::numAuxReturns
               && ! model_.auxReturn (auxIndex_).effects.empty())
            model_.removeAuxReturnEffect (auxIndex_, 0);
    }
    else
    {
        while (true)
        {
            const auto* channel = model_.findChannel (channelId_);

            if (channel == nullptr || channel->effects.empty())
                break;

            model_.removeEffect (channelId_, 0);
        }
    }

    const auto addKind = [this] (const char* kind)
    {
        if (showingMaster_)
            model_.addMasterEffect (kind);
        else if (showingAux_)
            model_.addAuxReturnEffect (auxIndex_, kind);
        else
            model_.addEffect (channelId_, kind);
    };

    if (presetIndex == 3)
    {
        addKind ("eq");
        addKind ("compressor");
        addKind ("reverb");
    }
    else if (presetIndex == 4)
    {
        addKind ("compressor");
        addKind ("eq");
        addKind ("saturation");
    }
    else if (presetIndex == 5)
    {
        addKind ("eq");
        addKind ("compressor");
        addKind ("saturation");
    }

    selectedEffect_ = 0;
    rebuildControls();
    repaint();

    if (onChanged)
        onChanged();
}

void EffectPanel::moveSelected (int delta)
{
    const auto* effects = effectsPtr();

    if (effects == nullptr || selectedEffect_ < 0
        || selectedEffect_ >= static_cast<int> (effects->size()))
        return;

    const auto target = selectedEffect_ + delta;

    if (target < 0 || target >= static_cast<int> (effects->size()))
        return;

    const auto moved = showingMaster_
                           ? model_.moveMasterEffect (selectedEffect_, target)
                           : (showingAux_
                                  ? model_.moveAuxReturnEffect (auxIndex_, selectedEffect_, target)
                                  : model_.moveEffect (channelId_, selectedEffect_, target));

    if (! moved)
        return;

    selectedEffect_ = target;
    rebuildControls();
    repaint();

    if (onChanged)
        onChanged();
}

void EffectPanel::removeSelected()
{
    const auto* effects = effectsPtr();

    if (effects == nullptr || effects->empty())
        return;

    const auto removed = showingMaster_
                             ? model_.removeMasterEffect (selectedEffect_)
                             : (showingAux_
                                    ? model_.removeAuxReturnEffect (auxIndex_, selectedEffect_)
                                    : model_.removeEffect (channelId_, selectedEffect_));

    if (! removed)
        return;

    const auto* updated = effectsPtr();
    selectedEffect_ = updated != nullptr && ! updated->empty()
                          ? juce::jlimit (0, static_cast<int> (updated->size()) - 1, selectedEffect_)
                          : 0;

    rebuildControls();
    repaint();

    if (onChanged)
        onChanged();
}

void EffectPanel::setParameterValue (int effectIndex, const juce::String& paramId, float value)
{
    const auto* setting = effectAt (effectIndex);

    if (setting == nullptr)
        return;

    const auto changed = showingMaster_
                             ? model_.setMasterEffectParameter (effectIndex, paramId, value)
                             : (showingAux_
                                    ? model_.setAuxReturnEffectParameter (auxIndex_, effectIndex,
                                                                          paramId, value)
                                    : model_.setEffectParameter (channelId_, effectIndex, paramId,
                                                                 value));

    if (changed)
    {
        float minValue = 0.0f;
        float maxValue = 1.0f;

        if (const auto* setting = effectAt (effectIndex))
            if (auto effect = createBuiltinEffect (setting->kind))
                for (const auto& parameter : effect->getParameters())
                    if (parameter.id == paramId)
                    {
                        minValue = parameter.minValue;
                        maxValue = parameter.maxValue;
                        break;
                    }

        if (onParameterChanged)
            onParameterChanged (effectIndex, paramId, value, minValue, maxValue);

        if (onChanged)
            onChanged();
    }
}

void EffectPanel::rebuildControls()
{
    effectButtons_.clear();
    labels_.clear();
    controls_.clear();

    const auto* effects = effectsPtr();

    bypassButton_.setEnabled (effects != nullptr);
    const auto* channel = model_.findChannel (channelId_);
    bypassButton_.setToggleState (
        showingMaster_ ? model_.masterEffectsBypassed()
                       : (showingAux_ ? model_.auxReturn (auxIndex_).effectsBypassed
                                      : (channel != nullptr && channel->effectsBypassed)),
        juce::dontSendNotification);

    if (effects == nullptr || effects->empty())
    {
        moveUpButton_.setEnabled (false);
        moveDownButton_.setEnabled (false);
        removeButton_.setEnabled (false);
        return;
    }

    selectedEffect_ = juce::jlimit (0, static_cast<int> (effects->size()) - 1, selectedEffect_);

    for (int i = 0; i < static_cast<int> (effects->size()); ++i)
    {
        auto* button = new juce::TextButton (effects->at (static_cast<std::size_t> (i)).kind);
        effectButtons_.add (button);
        button->setToggleState (i == selectedEffect_, juce::dontSendNotification);
        button->onClick = [this, i] { selectEffect (i); };
        addAndMakeVisible (button);
    }

    moveUpButton_.setEnabled (selectedEffect_ > 0);
    moveDownButton_.setEnabled (selectedEffect_ + 1 < static_cast<int> (effects->size()));
    removeButton_.setEnabled (true);

    rebuildParameterControls();
}

void EffectPanel::rebuildParameterControls()
{
    labels_.clear();
    controls_.clear();

    const auto* effects = effectsPtr();

    if (effects == nullptr || effects->empty())
        return;

    selectedEffect_ = juce::jlimit (0, static_cast<int> (effects->size()) - 1, selectedEffect_);

    const auto& setting = effects->at (static_cast<std::size_t> (selectedEffect_));
    auto effect = createBuiltinEffect (setting.kind);

    if (effect == nullptr)
        return;

    for (const auto& parameter : effect->getParameters())
    {
        auto* label = new juce::Label();
        labels_.add (label);
        label->setText (parameter.name, juce::dontSendNotification);
        label->setColour (juce::Label::textColourId, Theme::textDim());
        addAndMakeVisible (label);

        const auto current = setting.params.contains (parameter.id)
                                 ? static_cast<float> (static_cast<double> (
                                       setting.params.getWithDefault (parameter.id, 0.0)))
                                 : parameter.defaultValue;

        if (! parameter.choices.isEmpty())
        {
            auto* box = new juce::ComboBox();
            controls_.add (box);

            for (int i = 0; i < parameter.choices.size(); ++i)
                box->addItem (parameter.choices[i], i + 1);

            const auto selected = juce::jlimit (
                1, parameter.choices.size(),
                static_cast<int> (std::lround (current - parameter.minValue)) + 1);
            box->setSelectedId (selected, juce::dontSendNotification);

            const auto effectIndex = selectedEffect_;
            const auto paramId = parameter.id;
            const auto minValue = parameter.minValue;
            box->onChange = [this, effectIndex, paramId, box, minValue]
            {
                const auto id = box->getSelectedId();

                if (id > 0)
                    setParameterValue (effectIndex, paramId, minValue + static_cast<float> (id - 1));
            };

            addAndMakeVisible (box);
        }
        else
        {
            auto* slider = new juce::Slider();
            controls_.add (slider);
            slider->setSliderStyle (juce::Slider::LinearBar);
            slider->setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 18);
            slider->setRange (static_cast<double> (parameter.minValue),
                              static_cast<double> (parameter.maxValue),
                              static_cast<double> (parameter.step));
            slider->setValue (static_cast<double> (current), juce::dontSendNotification);
            slider->setNumDecimalPlacesToDisplay (2);

            const auto effectIndex = selectedEffect_;
            const auto paramId = parameter.id;
            slider->onValueChange = [this, effectIndex, paramId, slider]
            {
                setParameterValue (effectIndex, paramId, static_cast<float> (slider->getValue()));
            };

            addAndMakeVisible (slider);
        }
    }

    resized();
}

void EffectPanel::paint (juce::Graphics& g)
{
    g.fillAll (Theme::panel().darker (0.25f));

    g.setColour (Theme::text());
    g.setFont (13.0f);
    const auto title = showingMaster_ ? juce::String ("Master")
                                     : (showingAux_ ? "Aux " + juce::String (auxIndex_ + 1)
                                                    : channelId_);
    g.drawText (title, getLocalBounds().removeFromTop (24).reduced (8, 0),
                juce::Justification::centredLeft);
}

void EffectPanel::mouseDown (const juce::MouseEvent& event)
{
    for (int i = 0; i < effectButtons_.size(); ++i)
        if (effectButtons_[i] == event.eventComponent)
        {
            dragEffectIndex_ = i;
            return;
        }
}

void EffectPanel::mouseUp (const juce::MouseEvent& event)
{
    if (dragEffectIndex_ < 0)
        return;

    const auto source = dragEffectIndex_;
    dragEffectIndex_ = -1;
    const auto position = event.getEventRelativeTo (this).getPosition();
    int target = -1;

    for (int i = 0; i < effectButtons_.size(); ++i)
        if (effectButtons_[i]->getBounds().contains (position))
        {
            target = i;
            break;
        }

    if (target < 0 || target == source)
        return;

    const auto moved = showingMaster_
                           ? model_.moveMasterEffect (source, target)
                           : (showingAux_
                                  ? model_.moveAuxReturnEffect (auxIndex_, source, target)
                                  : model_.moveEffect (channelId_, source, target));

    if (! moved)
        return;

    selectedEffect_ = target;
    rebuildControls();
    repaint();

    if (onChanged)
        onChanged();
}

void EffectPanel::resized()
{
    auto area = getLocalBounds().reduced (6);
    auto top = area.removeFromTop (22);
    closeButton_.setBounds (top.removeFromRight (56).reduced (1));
    bypassButton_.setBounds (top.removeFromRight (64).reduced (1));

    auto addRow = area.removeFromTop (24);
    kindBox_.setBounds (addRow.removeFromLeft (100).reduced (1));
    addButton_.setBounds (addRow.removeFromLeft (64).reduced (1));

    auto presetRow = area.removeFromTop (24);
    presetBox_.setBounds (presetRow.removeFromLeft (160).reduced (1));

    auto editRow = area.removeFromTop (22);
    moveUpButton_.setBounds (editRow.removeFromLeft (50).reduced (1));
    moveDownButton_.setBounds (editRow.removeFromLeft (56).reduced (1));
    removeButton_.setBounds (editRow.removeFromLeft (64).reduced (1));

    auto chain = area.removeFromTop (juce::jmin (80, effectButtons_.size() * 18));

    for (auto* button : effectButtons_)
        button->setBounds (chain.removeFromTop (18).reduced (1));

    const auto rows = juce::jmin (labels_.size(), controls_.size());

    for (int i = 0; i < rows; ++i)
    {
        auto row = area.removeFromTop (22);
        labels_[i]->setBounds (row.removeFromLeft (90));
        controls_[i]->setBounds (row.reduced (1));
    }
}

} // namespace prw
