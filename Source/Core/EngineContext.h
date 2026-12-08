// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <memory>
namespace tracktion { inline namespace engine { class Engine; class Edit; } }
namespace prw {

/** Owns the Tracktion Engine used by PRW.

    Lifetime/threading contract:
    - Construct and destroy an EngineContext on the JUCE message thread.
    - createEdit() must be called on the JUCE message thread.
    - Every Edit returned by createEdit() must be destroyed before the
      EngineContext that produced it.
*/
class EngineContext {
public:
    EngineContext();
    ~EngineContext();
    tracktion::engine::Engine* engine() const;
    std::unique_ptr<tracktion::engine::Edit> createEdit(const char* name);
private:
    std::unique_ptr<tracktion::engine::Engine> engine_;
};
}
