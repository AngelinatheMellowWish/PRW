// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include <juce_core/juce_core.h>

#include "Sound/InstrumentDescriptor.h"
#include "Sound/InstrumentRegistry.h"

using namespace prw;

namespace {

InstrumentDescriptor makeDescriptor (const juce::String& id, InstrumentEngine engine)
{
    InstrumentDescriptor descriptor;
    descriptor.id = id;
    descriptor.name = id;
    descriptor.engine = engine;
    descriptor.bank = 1;
    descriptor.preset = 2;
    descriptor.sfzPath = "/tmp/instrument.sfz";
    descriptor.midiChannel = 3;
    descriptor.articulations.add ("Sustain");
    return descriptor;
}

} // namespace

TEST_CASE ("instrument descriptor round-trips json for each engine")
{
    for (const auto engine : { InstrumentEngine::FluidSynth, InstrumentEngine::Sfizz,
                               InstrumentEngine::Sampler })
    {
        const auto descriptor = makeDescriptor ("inst", engine);
        const auto restored = InstrumentDescriptor::fromJson (descriptor.toJson());

        REQUIRE (restored.has_value());
        REQUIRE (restored->id == "inst");
        REQUIRE (restored->engine == engine);
        REQUIRE (restored->bank == 1);
        REQUIRE (restored->preset == 2);
        REQUIRE (restored->sfzPath == "/tmp/instrument.sfz");
        REQUIRE (restored->midiChannel == 3);
        REQUIRE (restored->articulations.contains ("Sustain"));

        REQUIRE (instrumentEngineName (engine) ==
                 instrumentEngineName (restored->engine));
    }

    REQUIRE (instrumentEngineFromName ("sfizz").value() == InstrumentEngine::Sfizz);
    REQUIRE_FALSE (instrumentEngineFromName ("nope").has_value());
}

TEST_CASE ("instrument registry registers and finds by id")
{
    InstrumentRegistry registry;
    juce::String error;

    REQUIRE (registry.add (makeDescriptor ("violin", InstrumentEngine::Sfizz), error));
    REQUIRE (registry.size() == 1);

    const auto* found = registry.find ("violin");
    REQUIRE (found != nullptr);
    REQUIRE (found->engine == InstrumentEngine::Sfizz);

    REQUIRE (registry.find ("missing") == nullptr);
    REQUIRE (registry.all().size() == 1);

    REQUIRE (registry.remove ("violin"));
    REQUIRE (registry.size() == 0);
}

TEST_CASE ("instrument registry rejects duplicate ids")
{
    InstrumentRegistry registry;
    juce::String error;

    REQUIRE (registry.add (makeDescriptor ("piano", InstrumentEngine::FluidSynth), error));

    error.clear();
    REQUIRE_FALSE (registry.add (makeDescriptor ("piano", InstrumentEngine::Sfizz), error));
    REQUIRE (error.isNotEmpty());
    REQUIRE (registry.size() == 1);
    REQUIRE (registry.find ("piano")->engine == InstrumentEngine::FluidSynth);
}

TEST_CASE ("instrument registry rejects an empty id")
{
    InstrumentRegistry registry;
    juce::String error;

    auto descriptor = makeDescriptor ("", InstrumentEngine::FluidSynth);

    REQUIRE_FALSE (registry.add (descriptor, error));
    REQUIRE (error.isNotEmpty());
    REQUIRE (registry.size() == 0);
}
