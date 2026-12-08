// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Audio/DeviceManager.h"
#include <cmath>

namespace prw {

DeviceManager::DeviceManager()
    : ownedManager_(std::make_unique<juce::AudioDeviceManager>()),
      manager_(ownedManager_.get())
{
}

DeviceManager::DeviceManager(juce::AudioDeviceManager& external)
    : manager_(&external), initialised_(true)
{
    // The engine owns setup for an external manager, so the wrapper may
    // configure it immediately without calling initialise().
}

DeviceManager::~DeviceManager() = default;

bool DeviceManager::initialise(juce::String& error)
{
    return initialise(0, 2, error);
}

bool DeviceManager::initialise(int numInputs, int numOutputs, juce::String& error)
{
    jassert (juce::MessageManager::existsAndIsCurrentThread());

    if (ownedManager_ == nullptr)
    {
        error = "DeviceManager is attached to an external manager; do not call initialise()";
        return false;
    }

    error = manager_->initialise(numInputs, numOutputs, nullptr, true);
    initialised_ = true;
    return error.isEmpty();
}

juce::StringArray DeviceManager::availableTypes() const
{
    juce::StringArray names;

    const auto& types = manager_->getAvailableDeviceTypes();
    for (auto* type : types)
        if (type != nullptr)
            names.add(type->getTypeName());

    return names;
}

juce::String DeviceManager::currentType() const
{
    if (auto* device = manager_->getCurrentAudioDevice())
        return device->getTypeName();

    return {};
}

juce::String DeviceManager::currentDeviceName() const
{
    if (auto* device = manager_->getCurrentAudioDevice())
        return device->getName();

    return {};
}

juce::Array<double> DeviceManager::supportedSampleRates()
{
    return { 44100.0, 48000.0, 88200.0, 96000.0 };
}

juce::AudioIODeviceType* DeviceManager::findType(const juce::String& typeName) const
{
    const auto& types = manager_->getAvailableDeviceTypes();
    for (auto* type : types)
        if (type != nullptr && type->getTypeName().equalsIgnoreCase(typeName))
            return type;

    return nullptr;
}

bool DeviceManager::setDevice(const juce::String& type,
                              const juce::String& name,
                              double sampleRate,
                              int bufferSize,
                              juce::String& error)
{
    return setDevice(type, name, sampleRate, bufferSize, 0, 2, error);
}

bool DeviceManager::setDevice(const juce::String& type,
                              const juce::String& name,
                              double sampleRate,
                              int bufferSize,
                              int numInputs,
                              int numOutputs,
                              juce::String& error)
{
    jassert (juce::MessageManager::existsAndIsCurrentThread());

    error.clear();

    if (! initialised_)
    {
        error = "Audio device manager is not initialised";
        return false;
    }

    if (type.isEmpty())
    {
        error = "Audio device type must not be empty";
        return false;
    }

    if (name.isEmpty())
    {
        error = "Audio device name must not be empty";
        return false;
    }

    if (sampleRate <= 0.0)
    {
        error = "Sample rate must be greater than zero (got " + juce::String(sampleRate) + ")";
        return false;
    }

    if (bufferSize <= 0)
    {
        error = "Buffer size must be greater than zero (got " + juce::String(bufferSize) + ")";
        return false;
    }

    auto* deviceType = findType(type);
    if (deviceType == nullptr)
    {
        error = "Unknown audio device type: " + type;
        return false;
    }

    const auto outputNames = deviceType->getDeviceNames(false);
    if (! outputNames.contains(name))
    {
        error = "No such audio device: " + name;
        return false;
    }

    juce::String inputName;
    if (numInputs > 0)
    {
        const auto inputNames = deviceType->getDeviceNames(true);
        if (inputNames.isEmpty())
        {
            error = "No audio input device available";
            return false;
        }

        inputName = inputNames.contains(name) ? name : inputNames[0];
    }

    // setCurrentAudioDeviceType may open a default device first, causing an
    // extra open and a possible ~1.5s sleep on a type change.
    manager_->setCurrentAudioDeviceType(deviceType->getTypeName(), true);

    auto setup = manager_->getAudioDeviceSetup();
    setup.outputDeviceName = name;
    setup.useDefaultOutputChannels = false;
    setup.outputChannels.clear();
    setup.outputChannels.setRange(0, numOutputs, true);

    if (numInputs > 0)
    {
        setup.inputDeviceName = inputName;
        setup.useDefaultInputChannels = false;
        setup.inputChannels.clear();
        setup.inputChannels.setRange(0, numInputs, true);
    }
    else
    {
        setup.inputDeviceName.clear();
        setup.useDefaultInputChannels = false;
        setup.inputChannels.clear();
    }

    error = manager_->setAudioDeviceSetup(setup, true);
    if (error.isNotEmpty())
        return false;

    const auto actual = manager_->getAudioDeviceSetup();

    if (! manager_->getCurrentAudioDeviceType().equalsIgnoreCase(deviceType->getTypeName()))
    {
        error = "Requested audio device type " + deviceType->getTypeName()
              + " not applied (device uses " + manager_->getCurrentAudioDeviceType() + ")";
        return false;
    }

    if (actual.outputDeviceName != name)
    {
        error = "Requested audio device " + name + " not applied (device uses "
              + actual.outputDeviceName + ")";
        return false;
    }

    const bool rateApplied = std::abs(actual.sampleRate - sampleRate) < 1.0e-6;
    if (! rateApplied || actual.bufferSize != bufferSize)
    {
        error = "Requested " + juce::String(sampleRate) + " Hz / " + juce::String(bufferSize)
              + " samples not applied (device uses " + juce::String(actual.sampleRate)
              + " Hz / " + juce::String(actual.bufferSize) + " samples)";
        return false;
    }

    return true;
}

juce::AudioDeviceManager& DeviceManager::native()
{
    return *manager_;
}

const juce::AudioDeviceManager& DeviceManager::native() const
{
    return *manager_;
}

} // namespace prw
