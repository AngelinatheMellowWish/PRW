// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include <atomic>
#include <cstdlib>
#include <malloc.h>
#include <new>
#include <random>

#include "Pattern/Pattern.h"
#include "Pattern/StepSequencer.h"

namespace {

std::atomic<bool> counting { false };
std::atomic<long> allocations { 0 };

} // namespace

void* operator new (std::size_t size)
{
    if (counting.load())
        ++allocations;

    if (auto* pointer = std::malloc (size == 0 ? 1 : size))
        return pointer;

    throw std::bad_alloc();
}

void* operator new[] (std::size_t size)
{
    return ::operator new (size);
}

void* operator new (std::size_t size, std::align_val_t alignment)
{
    if (counting.load())
        ++allocations;

    if (auto* pointer = _aligned_malloc (size == 0 ? 1 : size, static_cast<std::size_t> (alignment)))
        return pointer;

    throw std::bad_alloc();
}

void* operator new[] (std::size_t size, std::align_val_t alignment)
{
    return ::operator new (size, alignment);
}

void operator delete (void* pointer) noexcept { std::free (pointer); }
void operator delete (void* pointer, std::size_t) noexcept { std::free (pointer); }
void operator delete[] (void* pointer) noexcept { std::free (pointer); }
void operator delete[] (void* pointer, std::size_t) noexcept { std::free (pointer); }
void operator delete (void* pointer, std::align_val_t) noexcept { _aligned_free (pointer); }
void operator delete (void* pointer, std::size_t, std::align_val_t) noexcept { _aligned_free (pointer); }
void operator delete[] (void* pointer, std::align_val_t) noexcept { _aligned_free (pointer); }
void operator delete[] (void* pointer, std::size_t, std::align_val_t) noexcept { _aligned_free (pointer); }

TEST_CASE ("step sequencer render performs no heap allocation")
{
    prw::Pattern pattern (4, 480, 4);

    for (int step = 0; step < pattern.getTotalSteps(); ++step)
        REQUIRE (pattern.addNote (step, prw::LogicalDrum::Kick, 0.8f, 1.0f));

    prw::StepRenderContext context;
    context.startBeat = 0.0;
    context.endBeat = 4.0;
    context.sampleRate = 48000.0;
    context.bpm = 120.0;

    juce::MidiBuffer buffer;
    buffer.ensureSize (static_cast<int> (pattern.notes().size()) + 16);

    std::mt19937 rng (1);

    buffer.clear();
    prw::StepSequencer::render (pattern, prw::DrumKitMap{}, context, rng, buffer);

    buffer.clear();
    allocations.store (0);
    counting.store (true);
    prw::StepSequencer::render (pattern, prw::DrumKitMap{}, context, rng, buffer);
    counting.store (false);

    INFO ("allocations during render = " << allocations.load());
    REQUIRE (allocations.load() == 0);
}
