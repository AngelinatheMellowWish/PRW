// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <juce_core/juce_core.h>

#include "Audio/MixerModel.h"

using namespace prw;
using Catch::Approx;

TEST_CASE ("mixer moves channels")
{
    MixerModel mixer;
    REQUIRE (mixer.addChannel ("a", "A"));
    REQUIRE (mixer.addChannel ("b", "B"));
    REQUIRE (mixer.addChannel ("c", "C"));

    REQUIRE (mixer.moveChannel ("a", 2));
    REQUIRE (mixer.channels()[0].id == "b");
    REQUIRE (mixer.channels()[1].id == "c");
    REQUIRE (mixer.channels()[2].id == "a");

    REQUIRE (mixer.moveChannel ("a", 0));
    REQUIRE (mixer.channels()[0].id == "a");

    REQUIRE_FALSE (mixer.moveChannel ("missing", 0));
}

TEST_CASE ("mixer renames channels")
{
    MixerModel mixer;
    REQUIRE (mixer.addChannel ("drums", "Drums"));

    REQUIRE (mixer.setChannelName ("drums", "  Percussion  "));
    REQUIRE (mixer.findChannel ("drums")->name == "Percussion");

    REQUIRE_FALSE (mixer.setChannelName ("drums", "   "));
    REQUIRE (mixer.findChannel ("drums")->name == "Percussion");

    REQUIRE_FALSE (mixer.setChannelName ("missing", "Nope"));
}

TEST_CASE ("mixer channel colours round-trip through json")
{
    MixerModel mixer;
    REQUIRE (mixer.addChannel ("drums", "Drums", "Rhythm", "#ff8800"));
    REQUIRE (mixer.findChannel ("drums")->colour == "#ff8800");

    REQUIRE (mixer.setChannelColour ("drums", "#112233"));
    REQUIRE (mixer.findChannel ("drums")->colour == "#112233");
    REQUIRE (mixer.setChannelColour ("drums", {}));
    REQUIRE (mixer.findChannel ("drums")->colour.isEmpty());
    REQUIRE_FALSE (mixer.setChannelColour ("missing", "#112233"));

    REQUIRE (mixer.setChannelColour ("drums", "#445566"));
    const auto restored = MixerModel::fromJson (mixer.toJson());
    REQUIRE (restored.findChannel ("drums") != nullptr);
    REQUIRE (restored.findChannel ("drums")->colour == "#445566");
}

TEST_CASE ("mixer clamps volume and pan")
{
    MixerModel mixer;
    REQUIRE (mixer.addChannel ("drums", "Drums"));

    REQUIRE (mixer.setVolumeDb ("drums", 100.0f));
    REQUIRE (mixer.findChannel ("drums")->volumeDb == Approx (12.0f));

    REQUIRE (mixer.setVolumeDb ("drums", -200.0f));
    REQUIRE (mixer.findChannel ("drums")->volumeDb == Approx (-60.0f));

    REQUIRE (mixer.setPan ("drums", 2.0f));
    REQUIRE (mixer.findChannel ("drums")->pan == Approx (1.0f));

    REQUIRE (mixer.setPan ("drums", -2.0f));
    REQUIRE (mixer.findChannel ("drums")->pan == Approx (-1.0f));
}

TEST_CASE ("mixer solo and mute interact")
{
    MixerModel mixer;
    REQUIRE (mixer.addChannel ("a", "A"));
    REQUIRE (mixer.addChannel ("b", "B"));

    REQUIRE (mixer.isAudible ("a"));
    REQUIRE (mixer.isAudible ("b"));

    REQUIRE (mixer.setSolo ("a", true));
    REQUIRE (mixer.isAudible ("a"));
    REQUIRE_FALSE (mixer.isAudible ("b"));

    REQUIRE (mixer.setMute ("a", true));
    REQUIRE_FALSE (mixer.isAudible ("a"));

    REQUIRE (mixer.setSolo ("a", false));
    REQUIRE_FALSE (mixer.isAudible ("a"));
    REQUIRE (mixer.isAudible ("b"));
}

TEST_CASE ("mixer clamps send levels")
{
    MixerModel mixer;
    REQUIRE (mixer.addChannel ("drums", "Drums"));

    REQUIRE (mixer.setSend ("drums", 0, 2.0f));
    REQUIRE (mixer.findChannel ("drums")->sends[0] == Approx (1.0f));

    REQUIRE (mixer.setSend ("drums", 1, -1.0f));
    REQUIRE (mixer.findChannel ("drums")->sends[1] == Approx (0.0f));

    REQUIRE_FALSE (mixer.setSend ("drums", 99, 0.5f));
}

TEST_CASE ("mixer updates peak meters")
{
    MixerModel mixer;
    REQUIRE (mixer.addChannel ("drums", "Drums"));

    mixer.setPeak ("drums", 0.5f, 0.75f);
    REQUIRE (mixer.findChannel ("drums")->peakLeft == Approx (0.5f));
    REQUIRE (mixer.findChannel ("drums")->peakRight == Approx (0.75f));
    REQUIRE (mixer.findChannel ("drums")->peakHold == Approx (0.75f));

    mixer.setPeak ("drums", 0.2f, 0.2f);
    REQUIRE (mixer.findChannel ("drums")->peakHold == Approx (0.74f));
    REQUIRE_FALSE (mixer.findChannel ("drums")->overload);

    mixer.setPeak ("drums", 1.0f, 1.0f);
    REQUIRE (mixer.findChannel ("drums")->overload);
}

TEST_CASE ("mixer aux returns persist volume and effects")
{
    MixerModel mixer;
    REQUIRE (mixer.setAuxReturnVolumeDb (0, -6.0f));
    REQUIRE (mixer.addAuxReturnEffect (0, "reverb"));
    REQUIRE (mixer.setAuxReturnEffectsBypassed (0, true));

    const auto restored = MixerModel::fromJson (mixer.toJson());
    REQUIRE (restored.auxReturns()[0].volumeDb == Approx (-6.0f));
    REQUIRE (restored.auxReturns()[0].effects.size() == 2);
    REQUIRE (restored.auxReturns()[0].effects[0].kind == "reverb");
    REQUIRE (restored.auxReturns()[0].effects[1].kind == "reverb");
    REQUIRE (restored.auxReturns()[0].effectsBypassed);
}

TEST_CASE ("mixer serialises channels")
{
    MixerModel mixer;
    REQUIRE (mixer.addChannel ("drums", "Drums"));
    REQUIRE (mixer.setVolumeDb ("drums", -6.0f));
    REQUIRE (mixer.setPan ("drums", 0.5f));
    REQUIRE (mixer.setMute ("drums", true));
    REQUIRE (mixer.setSolo ("drums", true));
    REQUIRE (mixer.setSend ("drums", 0, 0.25f));

    const auto restored = MixerModel::fromJson (mixer.toJson());
    const auto* channel = restored.findChannel ("drums");

    REQUIRE (channel != nullptr);
    REQUIRE (channel->name == "Drums");
    REQUIRE (channel->volumeDb == Approx (-6.0f));
    REQUIRE (channel->pan == Approx (0.5f));
    REQUIRE (channel->mute);
    REQUIRE (channel->solo);
    REQUIRE (channel->sends[0] == Approx (0.25f));
}

TEST_CASE ("mixer tracks channel effects")
{
    MixerModel mixer;
    REQUIRE (mixer.addChannel ("drums", "Drums"));
    REQUIRE (mixer.addEffect ("drums", "eq"));
    REQUIRE (mixer.findChannel ("drums")->effects.size() == 1);
    REQUIRE (mixer.setEffectsBypassed ("drums", true));
    REQUIRE (mixer.findChannel ("drums")->effectsBypassed);

    const auto restored = MixerModel::fromJson (mixer.toJson());
    REQUIRE (restored.findChannel ("drums") != nullptr);
    REQUIRE (restored.findChannel ("drums")->effects.size() == 1);
    REQUIRE (restored.findChannel ("drums")->effectsBypassed);
}

TEST_CASE ("mixer effect settings persist parameters")
{
    MixerModel mixer;
    REQUIRE (mixer.addChannel ("drums", "Drums"));
    REQUIRE (mixer.addEffect ("drums", "eq"));

    auto* channel = mixer.findChannel ("drums");
    REQUIRE (channel != nullptr);
    REQUIRE (channel->effects.size() == 1);
    REQUIRE (channel->effects[0].kind == "eq");
    REQUIRE (channel->effects[0].params.contains ("cutoff"));

    REQUIRE (mixer.setEffectParameter ("drums", 0, "cutoff", 1000.0f));
    REQUIRE (mixer.getEffectParameter ("drums", 0, "cutoff") == Approx (1000.0f));
    REQUIRE_FALSE (mixer.setEffectParameter ("drums", 0, "missing", 1.0f));

    const auto restored = MixerModel::fromJson (mixer.toJson());
    REQUIRE (restored.findChannel ("drums")->effects[0].params["cutoff"] == Approx (1000.0));
}

TEST_CASE ("mixer aux effect parameters persist")
{
    MixerModel mixer;
    REQUIRE (mixer.addAuxReturnEffect (0, "delay"));
    REQUIRE (mixer.setAuxReturnEffectParameter (0, 1, "delayMs", 500.0f));
    REQUIRE (mixer.getAuxReturnEffectParameter (0, 1, "delayMs") == Approx (500.0f));
    REQUIRE_FALSE (mixer.setAuxReturnEffectParameter (0, 9, "delayMs", 1.0f));

    const auto restored = MixerModel::fromJson (mixer.toJson());
    REQUIRE (restored.getAuxReturnEffectParameter (0, 1, "delayMs") == Approx (500.0f));
}

TEST_CASE ("legacy string effect arrays still load")
{
    auto* root = new juce::DynamicObject();
    juce::Array<juce::var> channels;
    auto* channel = new juce::DynamicObject();
    channel->setProperty ("id", "drums");
    channel->setProperty ("name", "Drums");
    juce::Array<juce::var> legacy;
    legacy.add ("reverb");
    channel->setProperty ("effects", legacy);
    channels.add (juce::var (channel));
    root->setProperty ("channels", channels);

    const auto model = MixerModel::fromJson (juce::var (root));
    const auto* restored = model.findChannel ("drums");
    REQUIRE (restored != nullptr);
    REQUIRE (restored->effects.size() == 1);
    REQUIRE (restored->effects[0].kind == "reverb");
}

TEST_CASE ("mixer rejects duplicate or empty channels")
{
    MixerModel mixer;
    REQUIRE (mixer.addChannel ("drums", "Drums"));
    REQUIRE_FALSE (mixer.addChannel ("drums", "Again"));
    REQUIRE_FALSE (mixer.addChannel ("", "Empty"));
    REQUIRE (mixer.removeChannel ("drums"));
    REQUIRE_FALSE (mixer.removeChannel ("drums"));
}

TEST_CASE ("mixer clamps and persists master volume")
{
    MixerModel mixer;
    mixer.setMasterVolumeDb (100.0f);
    REQUIRE (mixer.getMasterVolumeDb() == Approx (12.0f));

    mixer.setMasterVolumeDb (-200.0f);
    REQUIRE (mixer.getMasterVolumeDb() == Approx (-60.0f));

    const auto restored = MixerModel::fromJson (mixer.toJson());
    REQUIRE (restored.getMasterVolumeDb() == Approx (-60.0f));
}

TEST_CASE ("mixer aux strip edits pan mute solo")
{
    MixerModel mixer;
    REQUIRE (mixer.setAuxReturnPan (0, 2.0f));
    REQUIRE (mixer.auxReturns()[0].pan == Approx (1.0f));
    REQUIRE (mixer.setAuxReturnPan (0, -2.0f));
    REQUIRE (mixer.auxReturns()[0].pan == Approx (-1.0f));

    REQUIRE (mixer.setAuxReturnMute (0, true));
    REQUIRE (mixer.setAuxReturnSolo (0, true));
    REQUIRE (mixer.auxReturns()[0].mute);
    REQUIRE (mixer.auxReturns()[0].solo);
    REQUIRE_FALSE (mixer.setAuxReturnPan (9, 0.0f));
    REQUIRE_FALSE (mixer.setAuxReturnMute (9, true));
    REQUIRE_FALSE (mixer.setAuxReturnSolo (9, true));

    const auto restored = MixerModel::fromJson (mixer.toJson());
    REQUIRE (restored.auxReturns()[0].pan == Approx (-1.0f));
    REQUIRE (restored.auxReturns()[0].mute);
    REQUIRE (restored.auxReturns()[0].solo);
}

TEST_CASE ("mixer effect chain supports remove and reorder")
{
    MixerModel mixer;
    REQUIRE (mixer.addChannel ("drums", "Drums"));
    REQUIRE (mixer.addEffect ("drums", "eq"));
    REQUIRE (mixer.addEffect ("drums", "delay"));
    REQUIRE (mixer.addEffect ("drums", "reverb"));

    REQUIRE (mixer.moveEffect ("drums", 0, 2));
    REQUIRE (mixer.findChannel ("drums")->effects[0].kind == "delay");
    REQUIRE (mixer.findChannel ("drums")->effects[1].kind == "reverb");
    REQUIRE (mixer.findChannel ("drums")->effects[2].kind == "eq");

    REQUIRE (mixer.moveEffect ("drums", 2, 0));
    REQUIRE (mixer.findChannel ("drums")->effects[0].kind == "eq");
    REQUIRE (mixer.findChannel ("drums")->effects[1].kind == "delay");
    REQUIRE (mixer.findChannel ("drums")->effects[2].kind == "reverb");

    REQUIRE (mixer.removeEffect ("drums", 1));
    REQUIRE (mixer.findChannel ("drums")->effects.size() == 2);
    REQUIRE (mixer.findChannel ("drums")->effects[1].kind == "reverb");
    REQUIRE_FALSE (mixer.removeEffect ("drums", 9));
    REQUIRE_FALSE (mixer.moveEffect ("drums", 0, 9));

    const auto restored = MixerModel::fromJson (mixer.toJson());
    REQUIRE (restored.findChannel ("drums")->effects.size() == 2);
    REQUIRE (restored.findChannel ("drums")->effects[0].kind == "eq");
    REQUIRE (restored.findChannel ("drums")->effects[1].kind == "reverb");
}

TEST_CASE ("mixer aux effect chain supports remove and reorder")
{
    MixerModel mixer;
    REQUIRE (mixer.addAuxReturnEffect (0, "delay"));
    REQUIRE (mixer.addAuxReturnEffect (0, "eq"));

    REQUIRE (mixer.moveAuxReturnEffect (0, 2, 0));
    REQUIRE (mixer.auxReturns()[0].effects[0].kind == "eq");
    REQUIRE (mixer.auxReturns()[0].effects[1].kind == "reverb");
    REQUIRE (mixer.auxReturns()[0].effects[2].kind == "delay");

    REQUIRE (mixer.removeAuxReturnEffect (0, 1));
    REQUIRE (mixer.auxReturns()[0].effects.size() == 2);
    REQUIRE_FALSE (mixer.removeAuxReturnEffect (0, 9));
    REQUIRE_FALSE (mixer.moveAuxReturnEffect (0, 0, 9));
}

TEST_CASE ("mixer group mute and solo affect only the group")
{
    MixerModel mixer;
    REQUIRE (mixer.addChannel ("drums", "Drums", "Rhythm"));
    REQUIRE (mixer.addChannel ("bass", "Bass", "Rhythm"));
    REQUIRE (mixer.addChannel ("keys", "Keys", "Harmony"));

    REQUIRE (mixer.setGroupMute ("Rhythm", true));
    REQUIRE (mixer.findChannel ("drums")->mute);
    REQUIRE (mixer.findChannel ("bass")->mute);
    REQUIRE_FALSE (mixer.findChannel ("keys")->mute);

    REQUIRE (mixer.setGroupSolo ("Rhythm", true));
    REQUIRE (mixer.findChannel ("drums")->solo);
    REQUIRE (mixer.findChannel ("bass")->solo);
    REQUIRE_FALSE (mixer.findChannel ("keys")->solo);

    REQUIRE (mixer.setGroupMute ("Rhythm", false));
    REQUIRE_FALSE (mixer.findChannel ("drums")->mute);
    REQUIRE_FALSE (mixer.setGroupMute ("", true));
    REQUIRE_FALSE (mixer.setGroupSolo ("Missing", true));

    REQUIRE (mixer.setGroupVolumeDb ("Rhythm", -12.0f));
    REQUIRE (mixer.findChannel ("drums")->volumeDb == -12.0f);
    REQUIRE (mixer.findChannel ("bass")->volumeDb == -12.0f);
    REQUIRE (mixer.findChannel ("keys")->volumeDb == 0.0f);
    REQUIRE_FALSE (mixer.setGroupVolumeDb ("", 0.0f));

    REQUIRE (mixer.setGroupPan ("Rhythm", 0.5f));
    REQUIRE (mixer.findChannel ("drums")->pan == 0.5f);
    REQUIRE (mixer.findChannel ("bass")->pan == 0.5f);
    REQUIRE (mixer.findChannel ("keys")->pan == 0.0f);
    REQUIRE_FALSE (mixer.setGroupPan ("", 0.5f));

    REQUIRE (mixer.setGroupSend ("Rhythm", 1, 0.75f));
    REQUIRE (mixer.findChannel ("drums")->sends[1] == 0.75f);
    REQUIRE (mixer.findChannel ("bass")->sends[1] == 0.75f);
    REQUIRE (mixer.findChannel ("keys")->sends[1] == 0.0f);
    REQUIRE_FALSE (mixer.setGroupSend ("Rhythm", 9, 0.75f));
    REQUIRE_FALSE (mixer.setGroupSend ("", 1, 0.75f));
}

TEST_CASE ("mixer master effect chain persists and edits")
{
    MixerModel mixer;
    REQUIRE (mixer.addMasterEffect ("reverb"));
    REQUIRE (mixer.masterEffects().size() == 1);
    REQUIRE (mixer.setMasterEffectsBypassed (true));
    REQUIRE (mixer.masterEffectsBypassed());

    const auto restored = MixerModel::fromJson (mixer.toJson());
    REQUIRE (restored.masterEffects().size() == 1);
    REQUIRE (restored.masterEffectsBypassed());

    REQUIRE (mixer.moveMasterEffect (0, 0));
    REQUIRE_FALSE (mixer.moveMasterEffect (2, 0));
    REQUIRE_FALSE (mixer.removeMasterEffect (2));
    REQUIRE (mixer.removeMasterEffect (0));
    REQUIRE (mixer.masterEffects().empty());
}

TEST_CASE ("mixer channel groups round-trip through json")
{
    MixerModel mixer;
    REQUIRE (mixer.addChannel ("a", "A", "Rhythm"));
    REQUIRE (mixer.findChannel ("a")->group == "Rhythm");
    REQUIRE (mixer.setChannelGroup ("a", "Lead"));
    REQUIRE (mixer.findChannel ("a")->group == "Lead");
    REQUIRE_FALSE (mixer.setChannelGroup ("missing", "Lead"));

    const auto restored = MixerModel::fromJson (mixer.toJson());
    REQUIRE (restored.findChannel ("a") != nullptr);
    REQUIRE (restored.findChannel ("a")->group == "Lead");
}
