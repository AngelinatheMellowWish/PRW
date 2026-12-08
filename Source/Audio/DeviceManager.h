// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <juce_audio_devices/juce_audio_devices.h>
#include <memory>

namespace prw {

/** Thin, UI-free wrapper around juce::AudioDeviceManager.

    By default the wrapper owns its own manager. To share the manager already
    used by Tracktion Engine, construct it as
    `DeviceManager(engine.getDeviceManager().deviceManager)`; the Engine must
    outlive the wrapper. In that external-manager mode PRW must NOT call
    initialise(), because the engine owns the device setup.

    ASIO support is compiled in when PRW_ENABLE_ASIO is ON (default): CMake
    fetches the GPLv3 ASIO SDK headers, defines JUCE_ASIO=1 and adds the ASIO
    device type. When ASIO drivers are not installed the type is still listed
    but exposes no devices, and WASAPI/DirectSound remain available.
*/
class DeviceManager {
public:
    DeviceManager();
    explicit DeviceManager(juce::AudioDeviceManager& external);
    ~DeviceManager();

    DeviceManager(const DeviceManager&) = delete;
    DeviceManager& operator=(const DeviceManager&) = delete;

    /** Initialises with no inputs and up to two outputs. */
    bool initialise(juce::String& error);

    /** Initialises with the requested input/output channel counts. */
    bool initialise(int numInputs, int numOutputs, juce::String& error);

    /** Names of the available audio device types (e.g. "Windows Audio"). */
    juce::StringArray availableTypes() const;

    /** Name of the currently open device type, or an empty string. */
    juce::String currentType() const;

    /** Name of the currently open device, or an empty string. */
    juce::String currentDeviceName() const;

    /** The sample rates PRW offers when configuring a device. */
    static juce::Array<double> supportedSampleRates();

    /** Selects an output device, applying the requested rate/buffer. */
    bool setDevice(const juce::String& type,
                   const juce::String& name,
                   double sampleRate,
                   int bufferSize,
                   juce::String& error);

    /** Selects a device with explicit input/output channel counts. */
    bool setDevice(const juce::String& type,
                   const juce::String& name,
                   double sampleRate,
                   int bufferSize,
                   int numInputs,
                   int numOutputs,
                   juce::String& error);

    /** Access the underlying manager for wiring into Tracktion Engine. */
    juce::AudioDeviceManager& native();
    const juce::AudioDeviceManager& native() const;

private:
    juce::AudioIODeviceType* findType(const juce::String& typeName) const;

    std::unique_ptr<juce::AudioDeviceManager> ownedManager_;
    juce::AudioDeviceManager* manager_ = nullptr;
    bool initialised_ = false;
};

} // namespace prw
