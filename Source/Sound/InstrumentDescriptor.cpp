// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Sound/InstrumentDescriptor.h"

#include <cmath>

namespace prw {

namespace {

std::optional<int> readInt (const juce::var& value)
{
    if (value.isInt() || value.isInt64())
        return static_cast<int> (static_cast<juce::int64> (value));

    if (value.isDouble())
    {
        const auto number = static_cast<double> (value);

        if (std::isfinite (number) && number == std::floor (number))
            return static_cast<int> (number);
    }

    return std::nullopt;
}

} // namespace

juce::String instrumentEngineName (InstrumentEngine engine)
{
    switch (engine)
    {
        case InstrumentEngine::FluidSynth: return "FluidSynth";
        case InstrumentEngine::Sfizz:      return "Sfizz";
        case InstrumentEngine::Sampler:    return "Sampler";
    }

    return "FluidSynth";
}

std::optional<InstrumentEngine> instrumentEngineFromName (const juce::String& name)
{
    const auto trimmed = name.trim();

    for (const auto engine : { InstrumentEngine::FluidSynth, InstrumentEngine::Sfizz,
                               InstrumentEngine::Sampler })
    {
        if (trimmed.equalsIgnoreCase (instrumentEngineName (engine)))
            return engine;
    }

    return std::nullopt;
}

juce::var InstrumentDescriptor::toJson() const
{
    juce::Array<juce::var> articulationArray;
    articulationArray.ensureStorageAllocated (articulations.size());

    for (const auto& articulation : articulations)
        articulationArray.add (articulation);

    auto* object = new juce::DynamicObject();
    object->setProperty ("id", id);
    object->setProperty ("name", name);
    object->setProperty ("engine", instrumentEngineName (engine));
    object->setProperty ("bank", bank);
    object->setProperty ("preset", preset);
    object->setProperty ("sfzPath", sfzPath);
    object->setProperty ("midiChannel", midiChannel);
    object->setProperty ("articulations", articulationArray);
    return juce::var (object);
}

std::optional<InstrumentDescriptor> InstrumentDescriptor::fromJson (const juce::var& json)
{
    if (! json.isObject())
        return std::nullopt;

    const auto* object = json.getDynamicObject();

    if (object == nullptr)
        return std::nullopt;

    InstrumentDescriptor descriptor;
    descriptor.id = object->getProperty ("id").toString().trim();

    if (descriptor.id.isEmpty())
        return std::nullopt;

    descriptor.name = object->getProperty ("name").toString();
    descriptor.sfzPath = object->getProperty ("sfzPath").toString();

    if (const auto engine = instrumentEngineFromName (object->getProperty ("engine").toString()))
        descriptor.engine = *engine;

    if (const auto value = readInt (object->getProperty ("bank")))
        descriptor.bank = *value;

    if (const auto value = readInt (object->getProperty ("preset")))
        descriptor.preset = *value;

    if (const auto value = readInt (object->getProperty ("midiChannel")))
        descriptor.midiChannel = juce::jlimit (1, 16, *value);

    if (const auto* articulationArray = object->getProperty ("articulations").getArray())
    {
        for (const auto& articulation : *articulationArray)
        {
            const auto value = articulation.toString().trim();

            if (value.isNotEmpty())
                descriptor.articulations.addIfNotAlreadyThere (value);
        }
    }

    return descriptor;
}

} // namespace prw
