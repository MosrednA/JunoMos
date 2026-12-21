#pragma once

#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

/** What left the instrument last, for the meter and the display of the panel:
    the audio thread writes, the panel looks. A panel that reads while the
    audio thread writes may see a seam in the wave; it is only a picture. */
class OutputView
{
public:
    /** Enough for the display's search and window at 192 kHz (Scope.cpp). */
    static constexpr std::uint32_t size = 16384;

    /** For the audio thread. */
    void write (const float* left, const float* right, int count) noexcept
    {
        auto at = written.load (std::memory_order_relaxed);
        float highest = 0.0f;

        for (int i = 0; i < count; ++i)
        {
            samples[at++ % size].store (0.5f * (left[i] + right[i]), std::memory_order_relaxed);
            highest = std::fmax (highest, std::fmax (std::abs (left[i]), std::abs (right[i])));
        }

        written.store (at, std::memory_order_release);

        if (highest > peak.load (std::memory_order_relaxed))
            peak.store (highest, std::memory_order_relaxed);
    }

    /** The highest sample since the last call. With two panels open on one
        instance each would take a share; a host opens one. */
    float takePeak() noexcept { return peak.exchange (0.0f, std::memory_order_relaxed); }

    /** How many samples have been written; it goes round. */
    std::uint32_t count() const noexcept { return written.load (std::memory_order_acquire); }

    float sample (std::uint32_t at) const noexcept { return samples[at % size].load (std::memory_order_relaxed); }

private:
    std::array<std::atomic<float>, size> samples {};
    std::atomic<std::uint32_t> written { 0 };
    std::atomic<float> peak { 0.0f };
};
