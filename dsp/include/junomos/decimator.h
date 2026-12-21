#pragma once

#include <vector>

namespace junomos
{

/** Brings the oversampled voice sum down to the host rate: a linear-phase
    low-pass (windowed sinc, Kaiser window, about 90 dB of stopband) followed
    by keeping every factor-th sample. The design follows Kaiser's formulas
    (J. F. Kaiser, "Nonrecursive digital filter design using the I0-sinh
    window function", 1974). */
class Decimator
{
public:
    /** How many times over a circuit that makes new frequencies runs at this
        host rate: four times at 44.1 and 48 kHz, so 176 kHz or more. */
    static int factorFor (double sampleRate) noexcept { return sampleRate <= 50000.0 ? 4 : (sampleRate <= 100000.0 ? 2 : 1); }

    /** `factor` is 1, 2 or 4. Allocates; call it outside the audio thread. */
    void prepare (int factor);
    void reset() noexcept;

    /** Takes `factor` oversampled samples, returns one at the host rate. */
    double process (const double* input) noexcept;

    /** Delay in host-rate samples. */
    int latency() const noexcept { return factor == 1 ? 0 : tapsPerPhase / 2; }

    int oversampling() const noexcept { return factor; }

private:
    static constexpr int tapsPerPhase = 48;

    int factor = 1;
    int length = 1;
    int position = 0;
    std::vector<double> taps;
    std::vector<double> history;
};

} // namespace junomos
