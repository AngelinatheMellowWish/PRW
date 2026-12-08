// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <array>
#include <vector>

#include <juce_core/juce_core.h>

#include "Audio/Effects/BuiltinEffects.h"

namespace prw {

struct MixerChannel {
    juce::String id;
    juce::String name;
    juce::String group;
    juce::String colour;
    float volumeDb = 0.0f;
    float pan = 0.0f;
    bool mute = false;
    bool solo = false;
    std::array<float, 4> sends { 0.0f, 0.0f, 0.0f, 0.0f };
    std::vector<EffectSetting> effects;
    bool effectsBypassed = false;
    float peakLeft = 0.0f;
    float peakRight = 0.0f;
    float peakHold = 0.0f;
    bool overload = false;
};

class MixerModel {
public:
    MixerModel();

    static constexpr int numSends = 4;
    static constexpr int numAuxReturns = 4;

    bool addChannel (const juce::String& id, const juce::String& name,
                     const juce::String& group = {}, const juce::String& colour = {});
    bool removeChannel (const juce::String& id);
    bool setChannelName (const juce::String& id, const juce::String& name);
    bool setChannelGroup (const juce::String& id, const juce::String& group);
    bool setChannelColour (const juce::String& id, const juce::String& colour);
    bool setGroupMute (const juce::String& group, bool mute);
    bool setGroupSolo (const juce::String& group, bool solo);
    bool setGroupVolumeDb (const juce::String& group, float db);
    bool setGroupPan (const juce::String& group, float pan);
    bool setGroupSend (const juce::String& group, int index, float level);
    bool moveChannel (const juce::String& id, int newIndex);
    const MixerChannel* findChannel (const juce::String& id) const;
    MixerChannel* findChannel (const juce::String& id);
    const std::vector<MixerChannel>& channels() const;
    int size() const;

    bool setVolumeDb (const juce::String& id, float db);
    bool setPan (const juce::String& id, float pan);
    bool setMute (const juce::String& id, bool mute);
    bool setSolo (const juce::String& id, bool solo);
    bool setSend (const juce::String& id, int index, float level);
    bool addEffect (const juce::String& id, const juce::String& effectName);
    bool removeEffect (const juce::String& id, int effectIndex);
    bool moveEffect (const juce::String& id, int fromIndex, int toIndex);
    bool setEffectsBypassed (const juce::String& id, bool bypassed);
    bool setEffectParameter (const juce::String& id, int effectIndex,
                             const juce::String& paramId, float value);
    float getEffectParameter (const juce::String& id, int effectIndex,
                              const juce::String& paramId) const;
    void setPeak (const juce::String& id, float left, float right);

    void setMasterVolumeDb (float db);
    float getMasterVolumeDb() const;

    const std::vector<EffectSetting>& masterEffects() const;
    std::vector<EffectSetting>& masterEffects();
    bool masterEffectsBypassed() const;
    bool addMasterEffect (const juce::String& effectName);
    bool removeMasterEffect (int effectIndex);
    bool moveMasterEffect (int fromIndex, int toIndex);
    bool setMasterEffectsBypassed (bool bypassed);
    bool setMasterEffectParameter (int effectIndex, const juce::String& paramId, float value);
    float getMasterEffectParameter (int effectIndex, const juce::String& paramId) const;

    const std::array<MixerChannel, (size_t) numAuxReturns>& auxReturns() const;
    MixerChannel& auxReturn (int index);
    bool setAuxReturnVolumeDb (int index, float db);
    bool setAuxReturnPan (int index, float pan);
    bool setAuxReturnMute (int index, bool mute);
    bool setAuxReturnSolo (int index, bool solo);
    bool addAuxReturnEffect (int index, const juce::String& effectName);
    bool removeAuxReturnEffect (int index, int effectIndex);
    bool moveAuxReturnEffect (int index, int fromIndex, int toIndex);
    bool setAuxReturnEffectsBypassed (int index, bool bypassed);
    bool setAuxReturnEffectParameter (int index, int effectIndex,
                                      const juce::String& paramId, float value);
    float getAuxReturnEffectParameter (int index, int effectIndex,
                                       const juce::String& paramId) const;

    bool isAudible (const juce::String& id) const;

    juce::var toJson() const;
    static MixerModel fromJson (const juce::var& json);

private:
    std::vector<MixerChannel> channels_;
    std::array<MixerChannel, (size_t) numAuxReturns> auxReturns_ {};
    float masterVolumeDb_ = 0.0f;
    std::vector<EffectSetting> masterEffects_;
    bool masterEffectsBypassed_ = false;
};

} // namespace prw
