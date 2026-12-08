// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include "Audio/DeviceManager.h"
#include <cmath>

namespace {

bool isWasapiType(const juce::String& type)
{
    return type.containsIgnoreCase("Windows Audio")
        || type.containsIgnoreCase("WASAPI");
}

juce::String preferredWindowsType(const juce::StringArray& types)
{
    for (const auto& type : types)
        if (isWasapiType(type))
            return type;

    return types.isEmpty() ? juce::String() : types[0];
}

} // namespace

TEST_CASE("device manager advertises expected sample rates")
{
    const auto rates = prw::DeviceManager::supportedSampleRates();

    REQUIRE(rates.contains(44100.0));
    REQUIRE(rates.contains(48000.0));
    REQUIRE(rates.contains(88200.0));
    REQUIRE(rates.contains(96000.0));
}

TEST_CASE("device manager exposes audio device types")
{
    prw::DeviceManager deviceManager;
    const auto types = deviceManager.availableTypes();

    INFO("availableTypes() = " << types.joinIntoString(", "));
    REQUIRE_FALSE(types.isEmpty());

   #if JUCE_WINDOWS
    bool foundWasapiType = false;

    for (const auto& type : types)
        if (isWasapiType(type))
            foundWasapiType = true;

    INFO("availableTypes() = " << types.joinIntoString(", "));
    REQUIRE(foundWasapiType);
   #endif
}

#if JUCE_WINDOWS && JUCE_ASIO
TEST_CASE("device manager exposes the ASIO device type when enabled")
{
    prw::DeviceManager deviceManager;
    const auto types = deviceManager.availableTypes();

    INFO("availableTypes() = " << types.joinIntoString(", "));

    bool foundAsioType = false;

    for (const auto& type : types)
        if (type.containsIgnoreCase("ASIO"))
            foundAsioType = true;

    REQUIRE(foundAsioType);
}
#endif

#if JUCE_WINDOWS && JUCE_ASIO
TEST_CASE("device manager enumerates ASIO drivers when installed")
{
    prw::DeviceManager deviceManager;
    auto& native = deviceManager.native();

    juce::AudioIODeviceType* asioType = nullptr;

    for (auto* type : native.getAvailableDeviceTypes())
        if (type != nullptr && type->getTypeName().containsIgnoreCase("ASIO"))
            asioType = type;

    REQUIRE(asioType != nullptr);

    asioType->scanForDevices();
    const auto names = asioType->getDeviceNames(false);

    INFO("ASIO drivers: " << names.joinIntoString(", "));

    if (names.isEmpty())
    {
        WARN("No ASIO drivers installed; type enumeration only");
        return;
    }

    REQUIRE(names.size() > 0);
}
#endif

TEST_CASE("device manager can be constructed over an external manager")
{
    juce::AudioDeviceManager external;
    prw::DeviceManager deviceManager(external);

    REQUIRE(&deviceManager.native() == &external);
}

TEST_CASE("external manager rejects initialise")
{
    juce::AudioDeviceManager external;
    prw::DeviceManager deviceManager(external);
    juce::String error;

    REQUIRE_FALSE(deviceManager.initialise(error));

    INFO("error = " << error);
    REQUIRE(error.isNotEmpty());
    REQUIRE_THAT(error.toStdString(), Catch::Matchers::ContainsSubstring("external"));
}

TEST_CASE("external manager allows setDevice without initialise")
{
    juce::AudioDeviceManager external;
    prw::DeviceManager deviceManager(external);
    juce::String error;

    REQUIRE_FALSE(deviceManager.setDevice("__no_type__", "__no_device__", 48000.0, 256, error));

    INFO("error = " << error);
    REQUIRE_THAT(error.toStdString(), Catch::Matchers::ContainsSubstring("Unknown audio device type"));
    REQUIRE_THAT(error.toStdString(), !Catch::Matchers::ContainsSubstring("not initialised"));
}

TEST_CASE("device manager initialises without crashing")
{
    prw::DeviceManager deviceManager;
    juce::String error;
    bool initialised = false;

    REQUIRE_NOTHROW(initialised = deviceManager.initialise(error));

    INFO("initialise returned " << (initialised ? "true" : "false")
                                << " with error: " << error);

    if (initialised)
    {
        REQUIRE(error.isEmpty());
        REQUIRE(deviceManager.currentDeviceName().isNotEmpty());
    }
    else
    {
        REQUIRE(error.isNotEmpty());
    }
}

TEST_CASE("device manager initialises with explicit channel counts")
{
    prw::DeviceManager deviceManager;
    juce::String error;
    bool initialised = false;

    REQUIRE_NOTHROW(initialised = deviceManager.initialise(2, 2, error));

    INFO("initialise(2, 2) returned " << (initialised ? "true" : "false")
                                      << " with error: " << error);
    REQUIRE(initialised == error.isEmpty());
}

TEST_CASE("device manager rejects an unknown device")
{
    prw::DeviceManager deviceManager;
    juce::String error;

    const bool initialised = deviceManager.initialise(error);
    if (! initialised)
    {
        WARN("No audio hardware available; skipping device-selection test: " + error);
        return;
    }

    const auto types = deviceManager.availableTypes();
    INFO("availableTypes() = " << types.joinIntoString(", "));
    REQUIRE_FALSE(types.isEmpty());

    const auto type = preferredWindowsType(types);

    juce::String setError;
    const bool selected = deviceManager.setDevice(type, "__no_such_device__", 48000.0, 256, setError);

    INFO("type = " << type << ", setError = " << setError);
    REQUIRE_FALSE(selected);
    REQUIRE_THAT(setError.toStdString(), Catch::Matchers::ContainsSubstring("No such audio device"));
}

TEST_CASE("device manager rejects an unknown device type")
{
    prw::DeviceManager deviceManager;
    juce::String error;

    const bool initialised = deviceManager.initialise(error);
    if (! initialised)
    {
        WARN("No audio hardware available; skipping device-type test: " + error);
        return;
    }

    juce::String setError;
    const bool selected = deviceManager.setDevice("__no_such_type__", deviceManager.currentDeviceName(), 48000.0, 256, setError);

    INFO("setError = " << setError);
    REQUIRE_FALSE(selected);
    REQUIRE_THAT(setError.toStdString(), Catch::Matchers::ContainsSubstring("Unknown audio device type"));
}

TEST_CASE("device manager applies an existing device format")
{
    prw::DeviceManager deviceManager;
    juce::String error;

    const bool initialised = deviceManager.initialise(error);
    if (! initialised)
    {
        WARN("No audio hardware available; skipping format round-trip test: " + error);
        return;
    }

    auto& native = deviceManager.native();
    const auto before = native.getAudioDeviceSetup();
    const auto type = native.getCurrentAudioDeviceType();
    const auto name = before.outputDeviceName;

    if (type.isEmpty() || name.isEmpty() || before.sampleRate <= 0.0 || before.bufferSize <= 0)
    {
        WARN("Current device did not report a usable format; skipping round-trip test");
        return;
    }

    juce::String setError;
    const bool selected = deviceManager.setDevice(type, name, before.sampleRate, before.bufferSize, setError);

    INFO("type = " << type << ", name = " << name << ", setError = " << setError);
    REQUIRE(selected);

    const auto after = native.getAudioDeviceSetup();
    REQUIRE(after.outputDeviceName == name);
    REQUIRE(std::abs(after.sampleRate - before.sampleRate) < 1.0e-6);
    REQUIRE(after.bufferSize == before.bufferSize);
    REQUIRE(native.getCurrentAudioDeviceType().equalsIgnoreCase(type));
}

TEST_CASE("supported sample rates are stable across calls")
{
    const auto first = prw::DeviceManager::supportedSampleRates();
    const auto second = prw::DeviceManager::supportedSampleRates();

    REQUIRE(first.size() == 4);
    REQUIRE(first.size() == second.size());
    REQUIRE(first == second);
}
