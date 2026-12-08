// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Audio/MixerModel.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace prw {

namespace {

double readNumber (const juce::var& value, double fallback)
{
    if (value.isInt() || value.isInt64())
        return static_cast<double> (static_cast<juce::int64> (value));

    if (value.isDouble())
    {
        const auto number = static_cast<double> (value);

        if (std::isfinite (number))
            return number;
    }

    return fallback;
}

float clampChannelDb (float db)
{
    return juce::jlimit (-60.0f, 12.0f, db);
}

bool applyEffectParameter (EffectSetting& setting, const juce::String& paramId, float value)
{
    auto effect = createBuiltinEffect (setting.kind);

    if (effect == nullptr)
        return false;

    for (const auto& parameter : effect->getParameters())
    {
        if (parameter.id != paramId)
            continue;

        setting.params.set (paramId, static_cast<double> (parameter.clamp (value)));
        return true;
    }

    return false;
}

float readEffectParameter (const EffectSetting& setting, const juce::String& paramId)
{
    if (setting.params.contains (paramId))
        return static_cast<float> (static_cast<double> (setting.params.getWithDefault (paramId, 0.0)));

    if (auto effect = createBuiltinEffect (setting.kind))
        return effect->getParameterValue (paramId);

    return 0.0f;
}

juce::var effectSettingToJson (const EffectSetting& setting)
{
    auto* object = new juce::DynamicObject();
    object->setProperty ("kind", setting.kind);

    auto* params = new juce::DynamicObject();

    for (int i = 0; i < setting.params.size(); ++i)
        params->setProperty (setting.params.getName (i),
                             static_cast<double> (setting.params.getValueAt (i)));

    object->setProperty ("params", juce::var (params));
    return juce::var (object);
}

bool moveEffectSetting (std::vector<EffectSetting>& effects, int fromIndex, int toIndex)
{
    const auto size = static_cast<int> (effects.size());

    if (fromIndex < 0 || fromIndex >= size || toIndex < 0 || toIndex >= size)
        return false;

    if (fromIndex == toIndex)
        return true;

    auto setting = std::move (effects[static_cast<std::size_t> (fromIndex)]);
    effects.erase (effects.begin() + fromIndex);
    effects.insert (effects.begin() + toIndex, std::move (setting));
    return true;
}

EffectSetting effectSettingFromJson (const juce::var& value)
{
    if (value.isString())
        return makeDefaultEffectSetting (value.toString());

    const auto* object = value.isObject() ? value.getDynamicObject() : nullptr;

    if (object == nullptr)
        return {};

    auto setting = makeDefaultEffectSetting (object->getProperty ("kind").toString());

    if (setting.kind.isEmpty())
        return {};

    if (const auto* params = object->getProperty ("params").getDynamicObject())
        for (const auto& property : params->getProperties())
            applyEffectParameter (setting, property.name.toString(),
                                  static_cast<float> (readNumber (property.value, 0.0)));

    return setting;
}

} // namespace

MixerModel::MixerModel()
{
    for (int i = 0; i < numAuxReturns; ++i)
    {
        auto& aux = auxReturns_[static_cast<std::size_t> (i)];
        aux.id = "aux-" + juce::String (i + 1);
        aux.name = "Aux " + juce::String (i + 1);
        aux.effects.push_back (makeDefaultEffectSetting ("reverb"));
    }
}

const std::array<MixerChannel, (size_t) MixerModel::numAuxReturns>& MixerModel::auxReturns() const
{
    return auxReturns_;
}

MixerChannel& MixerModel::auxReturn (int index)
{
    return auxReturns_[static_cast<std::size_t> (juce::jlimit (0, numAuxReturns - 1, index))];
}

bool MixerModel::setAuxReturnVolumeDb (int index, float db)
{
    if (index < 0 || index >= numAuxReturns)
        return false;

    auxReturn (index).volumeDb = clampChannelDb (db);
    return true;
}

bool MixerModel::setAuxReturnPan (int index, float pan)
{
    if (index < 0 || index >= numAuxReturns)
        return false;

    auxReturn (index).pan = juce::jlimit (-1.0f, 1.0f, pan);
    return true;
}

bool MixerModel::setAuxReturnMute (int index, bool mute)
{
    if (index < 0 || index >= numAuxReturns)
        return false;

    auxReturn (index).mute = mute;
    return true;
}

bool MixerModel::setAuxReturnSolo (int index, bool solo)
{
    if (index < 0 || index >= numAuxReturns)
        return false;

    auxReturn (index).solo = solo;
    return true;
}

bool MixerModel::addAuxReturnEffect (int index, const juce::String& effectName)
{
    if (index < 0 || index >= numAuxReturns)
        return false;

    if (effectName.isNotEmpty())
        auxReturn (index).effects.push_back (makeDefaultEffectSetting (effectName));

    return true;
}

bool MixerModel::removeAuxReturnEffect (int index, int effectIndex)
{
    if (index < 0 || index >= numAuxReturns)
        return false;

    auto& effects = auxReturn (index).effects;

    if (effectIndex < 0 || effectIndex >= static_cast<int> (effects.size()))
        return false;

    effects.erase (effects.begin() + effectIndex);
    return true;
}

bool MixerModel::moveAuxReturnEffect (int index, int fromIndex, int toIndex)
{
    if (index < 0 || index >= numAuxReturns)
        return false;

    return moveEffectSetting (auxReturn (index).effects, fromIndex, toIndex);
}

bool MixerModel::setAuxReturnEffectsBypassed (int index, bool bypassed)
{
    if (index < 0 || index >= numAuxReturns)
        return false;

    auxReturn (index).effectsBypassed = bypassed;
    return true;
}

bool MixerModel::addChannel (const juce::String& id, const juce::String& name,
                             const juce::String& group, const juce::String& colour)
{
    const auto trimmed = id.trim();

    if (trimmed.isEmpty() || findChannel (trimmed) != nullptr)
        return false;

    MixerChannel channel;
    channel.id = trimmed;
    channel.name = name.isNotEmpty() ? name : trimmed;
    channel.group = group.trim();
    channel.colour = colour.trim();
    channels_.push_back (std::move (channel));
    return true;
}

bool MixerModel::removeChannel (const juce::String& id)
{
    const auto previousSize = channels_.size();

    channels_.erase (std::remove_if (channels_.begin(), channels_.end(),
                                     [&id] (const MixerChannel& channel)
                                     {
                                         return channel.id == id;
                                     }),
                     channels_.end());

    return channels_.size() != previousSize;
}

bool MixerModel::setChannelGroup (const juce::String& id, const juce::String& group)
{
    for (auto& channel : channels_)
    {
        if (channel.id == id)
        {
            channel.group = group.trim();
            return true;
        }
    }

    return false;
}

bool MixerModel::setChannelColour (const juce::String& id, const juce::String& colour)
{
    for (auto& channel : channels_)
    {
        if (channel.id == id)
        {
            channel.colour = colour.trim();
            return true;
        }
    }

    return false;
}

bool MixerModel::setGroupMute (const juce::String& group, bool mute)
{
    const auto trimmed = group.trim();

    if (trimmed.isEmpty())
        return false;

    bool changed = false;

    for (auto& channel : channels_)
        if (channel.group.equalsIgnoreCase (trimmed))
        {
            channel.mute = mute;
            changed = true;
        }

    return changed;
}

bool MixerModel::setGroupSolo (const juce::String& group, bool solo)
{
    const auto trimmed = group.trim();

    if (trimmed.isEmpty())
        return false;

    bool changed = false;

    for (auto& channel : channels_)
        if (channel.group.equalsIgnoreCase (trimmed))
        {
            channel.solo = solo;
            changed = true;
        }

    return changed;
}

bool MixerModel::setGroupVolumeDb (const juce::String& group, float db)
{
    const auto trimmed = group.trim();

    if (trimmed.isEmpty())
        return false;

    bool changed = false;
    const auto clamped = clampChannelDb (db);

    for (auto& channel : channels_)
        if (channel.group.equalsIgnoreCase (trimmed))
        {
            channel.volumeDb = clamped;
            changed = true;
        }

    return changed;
}

bool MixerModel::setGroupPan (const juce::String& group, float pan)
{
    const auto trimmed = group.trim();

    if (trimmed.isEmpty())
        return false;

    bool changed = false;
    const auto clamped = juce::jlimit (-1.0f, 1.0f, pan);

    for (auto& channel : channels_)
        if (channel.group.equalsIgnoreCase (trimmed))
        {
            channel.pan = clamped;
            changed = true;
        }

    return changed;
}

bool MixerModel::setGroupSend (const juce::String& group, int index, float level)
{
    const auto trimmed = group.trim();

    if (trimmed.isEmpty() || index < 0 || index >= numSends)
        return false;

    bool changed = false;
    const auto clamped = juce::jlimit (0.0f, 1.0f, level);

    for (auto& channel : channels_)
        if (channel.group.equalsIgnoreCase (trimmed))
        {
            channel.sends[static_cast<std::size_t> (index)] = clamped;
            changed = true;
        }

    return changed;
}

bool MixerModel::setChannelName (const juce::String& id, const juce::String& name)
{
    const auto trimmed = name.trim();

    if (trimmed.isEmpty())
        return false;

    for (auto& channel : channels_)
    {
        if (channel.id == id)
        {
            channel.name = trimmed;
            return true;
        }
    }

    return false;
}

bool MixerModel::moveChannel (const juce::String& id, int newIndex)
{
    const auto size = static_cast<int> (channels_.size());

    if (size <= 0)
        return false;

    int from = -1;

    for (int i = 0; i < size; ++i)
        if (channels_[static_cast<std::size_t> (i)].id == id)
        {
            from = i;
            break;
        }

    if (from < 0)
        return false;

    const auto target = juce::jlimit (0, size - 1, newIndex);

    if (from == target)
        return true;

    auto channel = channels_[static_cast<std::size_t> (from)];
    channels_.erase (channels_.begin() + from);
    channels_.insert (channels_.begin() + target, channel);
    return true;
}

const MixerChannel* MixerModel::findChannel (const juce::String& id) const
{
    for (const auto& channel : channels_)
        if (channel.id == id)
            return &channel;

    return nullptr;
}

MixerChannel* MixerModel::findChannel (const juce::String& id)
{
    for (auto& channel : channels_)
        if (channel.id == id)
            return &channel;

    return nullptr;
}

const std::vector<MixerChannel>& MixerModel::channels() const
{
    return channels_;
}

int MixerModel::size() const
{
    return static_cast<int> (channels_.size());
}

bool MixerModel::setVolumeDb (const juce::String& id, float db)
{
    if (auto* channel = findChannel (id))
    {
        channel->volumeDb = clampChannelDb (db);
        return true;
    }

    return false;
}

bool MixerModel::setPan (const juce::String& id, float pan)
{
    if (auto* channel = findChannel (id))
    {
        channel->pan = juce::jlimit (-1.0f, 1.0f, pan);
        return true;
    }

    return false;
}

bool MixerModel::setMute (const juce::String& id, bool mute)
{
    if (auto* channel = findChannel (id))
    {
        channel->mute = mute;
        return true;
    }

    return false;
}

bool MixerModel::setSolo (const juce::String& id, bool solo)
{
    if (auto* channel = findChannel (id))
    {
        channel->solo = solo;
        return true;
    }

    return false;
}

bool MixerModel::setSend (const juce::String& id, int index, float level)
{
    if (index < 0 || index >= numSends)
        return false;

    if (auto* channel = findChannel (id))
    {
        channel->sends[static_cast<std::size_t> (index)] = juce::jlimit (0.0f, 1.0f, level);
        return true;
    }

    return false;
}

bool MixerModel::addEffect (const juce::String& id, const juce::String& effectName)
{
    if (auto* channel = findChannel (id))
    {
        if (effectName.isNotEmpty())
            channel->effects.push_back (makeDefaultEffectSetting (effectName));

        return true;
    }

    return false;
}

bool MixerModel::removeEffect (const juce::String& id, int effectIndex)
{
    auto* channel = findChannel (id);

    if (channel == nullptr || effectIndex < 0
        || effectIndex >= static_cast<int> (channel->effects.size()))
        return false;

    channel->effects.erase (channel->effects.begin() + effectIndex);
    return true;
}

bool MixerModel::moveEffect (const juce::String& id, int fromIndex, int toIndex)
{
    auto* channel = findChannel (id);

    if (channel == nullptr)
        return false;

    return moveEffectSetting (channel->effects, fromIndex, toIndex);
}

bool MixerModel::setEffectsBypassed (const juce::String& id, bool bypassed)
{
    if (auto* channel = findChannel (id))
    {
        channel->effectsBypassed = bypassed;
        return true;
    }

    return false;
}

bool MixerModel::setEffectParameter (const juce::String& id, int effectIndex,
                                     const juce::String& paramId, float value)
{
    auto* channel = findChannel (id);

    if (channel == nullptr || effectIndex < 0
        || effectIndex >= static_cast<int> (channel->effects.size()))
        return false;

    return applyEffectParameter (channel->effects[static_cast<std::size_t> (effectIndex)],
                                 paramId, value);
}

float MixerModel::getEffectParameter (const juce::String& id, int effectIndex,
                                      const juce::String& paramId) const
{
    const auto* channel = findChannel (id);

    if (channel == nullptr || effectIndex < 0
        || effectIndex >= static_cast<int> (channel->effects.size()))
        return 0.0f;

    return readEffectParameter (channel->effects[static_cast<std::size_t> (effectIndex)], paramId);
}

bool MixerModel::setAuxReturnEffectParameter (int index, int effectIndex,
                                              const juce::String& paramId, float value)
{
    if (index < 0 || index >= numAuxReturns)
        return false;

    auto& aux = auxReturns_[static_cast<std::size_t> (index)];

    if (effectIndex < 0 || effectIndex >= static_cast<int> (aux.effects.size()))
        return false;

    return applyEffectParameter (aux.effects[static_cast<std::size_t> (effectIndex)],
                                 paramId, value);
}

float MixerModel::getAuxReturnEffectParameter (int index, int effectIndex,
                                               const juce::String& paramId) const
{
    if (index < 0 || index >= numAuxReturns)
        return 0.0f;

    const auto& aux = auxReturns_[static_cast<std::size_t> (index)];

    if (effectIndex < 0 || effectIndex >= static_cast<int> (aux.effects.size()))
        return 0.0f;

    return readEffectParameter (aux.effects[static_cast<std::size_t> (effectIndex)], paramId);
}

void MixerModel::setPeak (const juce::String& id, float left, float right)
{
    if (auto* channel = findChannel (id))
    {
        channel->peakLeft = left;
        channel->peakRight = right;
        channel->peakHold = juce::jmax (juce::jmax (left, right), channel->peakHold - 0.01f);
        channel->peakHold = juce::jlimit (0.0f, 1.0f, channel->peakHold);
        channel->overload = juce::jmax (left, right) >= 1.0f;
    }
}

bool MixerModel::isAudible (const juce::String& id) const
{
    const auto* channel = findChannel (id);

    if (channel == nullptr)
        return false;

    const bool anySolo = std::any_of (channels_.begin(), channels_.end(),
                                      [] (const MixerChannel& other)
                                      {
                                          return other.solo;
                                      });

    if (anySolo)
        return channel->solo && ! channel->mute;

    return ! channel->mute;
}

void MixerModel::setMasterVolumeDb (float db)
{
    masterVolumeDb_ = clampChannelDb (db);
}

float MixerModel::getMasterVolumeDb() const
{
    return masterVolumeDb_;
}

const std::vector<EffectSetting>& MixerModel::masterEffects() const
{
    return masterEffects_;
}

std::vector<EffectSetting>& MixerModel::masterEffects()
{
    return masterEffects_;
}

bool MixerModel::masterEffectsBypassed() const
{
    return masterEffectsBypassed_;
}

bool MixerModel::addMasterEffect (const juce::String& effectName)
{
    if (effectName.isNotEmpty())
        masterEffects_.push_back (makeDefaultEffectSetting (effectName));

    return effectName.isNotEmpty();
}

bool MixerModel::removeMasterEffect (int effectIndex)
{
    if (effectIndex < 0 || effectIndex >= static_cast<int> (masterEffects_.size()))
        return false;

    masterEffects_.erase (masterEffects_.begin() + effectIndex);
    return true;
}

bool MixerModel::moveMasterEffect (int fromIndex, int toIndex)
{
    return moveEffectSetting (masterEffects_, fromIndex, toIndex);
}

bool MixerModel::setMasterEffectsBypassed (bool bypassed)
{
    masterEffectsBypassed_ = bypassed;
    return true;
}

bool MixerModel::setMasterEffectParameter (int effectIndex, const juce::String& paramId,
                                           float value)
{
    if (effectIndex < 0 || effectIndex >= static_cast<int> (masterEffects_.size()))
        return false;

    return applyEffectParameter (masterEffects_[static_cast<std::size_t> (effectIndex)],
                                 paramId, value);
}

float MixerModel::getMasterEffectParameter (int effectIndex, const juce::String& paramId) const
{
    if (effectIndex < 0 || effectIndex >= static_cast<int> (masterEffects_.size()))
        return 0.0f;

    return readEffectParameter (masterEffects_[static_cast<std::size_t> (effectIndex)], paramId);
}

juce::var MixerModel::toJson() const
{
    juce::Array<juce::var> channelArray;
    channelArray.ensureStorageAllocated (size());

    for (const auto& channel : channels_)
    {
        juce::Array<juce::var> sendArray;
        sendArray.ensureStorageAllocated (numSends);

        for (const auto send : channel.sends)
            sendArray.add (send);

        juce::Array<juce::var> effectArray;

        for (const auto& effect : channel.effects)
            effectArray.add (effectSettingToJson (effect));

        auto* object = new juce::DynamicObject();
        object->setProperty ("id", channel.id);
        object->setProperty ("name", channel.name);
        object->setProperty ("group", channel.group);
        object->setProperty ("colour", channel.colour);
        object->setProperty ("volumeDb", channel.volumeDb);
        object->setProperty ("pan", channel.pan);
        object->setProperty ("mute", channel.mute);
        object->setProperty ("solo", channel.solo);
        object->setProperty ("sends", sendArray);
        object->setProperty ("effects", effectArray);
        object->setProperty ("effectsBypassed", channel.effectsBypassed);
        channelArray.add (juce::var (object));
    }

    juce::Array<juce::var> auxArray;

    for (const auto& aux : auxReturns_)
    {
        juce::Array<juce::var> effectArray;

        for (const auto& effect : aux.effects)
            effectArray.add (effectSettingToJson (effect));

        auto* object = new juce::DynamicObject();
        object->setProperty ("id", aux.id);
        object->setProperty ("name", aux.name);
        object->setProperty ("volumeDb", aux.volumeDb);
        object->setProperty ("pan", aux.pan);
        object->setProperty ("mute", aux.mute);
        object->setProperty ("solo", aux.solo);
        object->setProperty ("effects", effectArray);
        object->setProperty ("effectsBypassed", aux.effectsBypassed);
        auxArray.add (juce::var (object));
    }

    auto* root = new juce::DynamicObject();
    root->setProperty ("masterVolumeDb", masterVolumeDb_);

    juce::Array<juce::var> masterEffectArray;

    for (const auto& effect : masterEffects_)
        masterEffectArray.add (effectSettingToJson (effect));

    root->setProperty ("masterEffects", masterEffectArray);
    root->setProperty ("masterEffectsBypassed", masterEffectsBypassed_);
    root->setProperty ("channels", channelArray);
    root->setProperty ("auxReturns", auxArray);
    return juce::var (root);
}

MixerModel MixerModel::fromJson (const juce::var& json)
{
    MixerModel model;

    if (! json.isObject())
        return model;

    const auto* root = json.getDynamicObject();

    if (root == nullptr)
        return model;

    model.masterVolumeDb_ = clampChannelDb (static_cast<float> (
        readNumber (root->getProperty ("masterVolumeDb"), 0.0)));
    model.masterEffectsBypassed_ = static_cast<bool> (
        root->getProperty ("masterEffectsBypassed"));

    if (const auto* masterEffects = root->getProperty ("masterEffects").getArray())
        for (const auto& effect : *masterEffects)
        {
            auto setting = effectSettingFromJson (effect);

            if (setting.kind.isNotEmpty())
                model.masterEffects_.push_back (std::move (setting));
        }

    const auto* channelArray = root->getProperty ("channels").getArray();

    if (channelArray == nullptr)
        return model;

    for (const auto& value : *channelArray)
    {
        if (! value.isObject())
            continue;

        const auto* object = value.getDynamicObject();

        if (object == nullptr)
            continue;

        const auto id = object->getProperty ("id").toString().trim();

        if (id.isEmpty() || model.findChannel (id) != nullptr)
            continue;

        MixerChannel channel;
        channel.id = id;
        channel.name = object->getProperty ("name").toString();
        channel.group = object->getProperty ("group").toString().trim();
        channel.colour = object->getProperty ("colour").toString().trim();
        channel.volumeDb = clampChannelDb (static_cast<float> (
            readNumber (object->getProperty ("volumeDb"), 0.0)));
        channel.pan = juce::jlimit (-1.0f, 1.0f, static_cast<float> (
            readNumber (object->getProperty ("pan"), 0.0)));
        channel.mute = static_cast<bool> (object->getProperty ("mute"));
        channel.solo = static_cast<bool> (object->getProperty ("solo"));

        if (const auto* sendArray = object->getProperty ("sends").getArray())
        {
            const auto count = juce::jmin (numSends, sendArray->size());

            for (int i = 0; i < count; ++i)
                channel.sends[static_cast<std::size_t> (i)] =
                    juce::jlimit (0.0f, 1.0f, static_cast<float> (readNumber ((*sendArray)[i], 0.0)));
        }

        if (const auto* effectArray = object->getProperty ("effects").getArray())
            for (const auto& effect : *effectArray)
            {
                auto setting = effectSettingFromJson (effect);

                if (setting.kind.isNotEmpty())
                    channel.effects.push_back (std::move (setting));
            }

        channel.effectsBypassed = static_cast<bool> (object->getProperty ("effectsBypassed"));

        model.channels_.push_back (std::move (channel));
    }

    if (const auto* auxArray = root->getProperty ("auxReturns").getArray())
    {
        int index = 0;

        for (const auto& value : *auxArray)
        {
            if (index >= numAuxReturns)
                break;

            const auto* object = value.isObject() ? value.getDynamicObject() : nullptr;

            if (object != nullptr)
            {
                auto& aux = model.auxReturns_[static_cast<std::size_t> (index)];
                aux.volumeDb = clampChannelDb (static_cast<float> (
                    readNumber (object->getProperty ("volumeDb"), aux.volumeDb)));
                aux.pan = juce::jlimit (-1.0f, 1.0f, static_cast<float> (
                    readNumber (object->getProperty ("pan"), aux.pan)));
                aux.mute = static_cast<bool> (object->getProperty ("mute"));
                aux.solo = static_cast<bool> (object->getProperty ("solo"));
                aux.effectsBypassed = static_cast<bool> (object->getProperty ("effectsBypassed"));
                aux.effects.clear();

                if (const auto* effectArray = object->getProperty ("effects").getArray())
                    for (const auto& effect : *effectArray)
                    {
                        auto setting = effectSettingFromJson (effect);

                        if (setting.kind.isNotEmpty())
                            aux.effects.push_back (std::move (setting));
                    }
            }

            ++index;
        }
    }

    return model;
}

} // namespace prw
