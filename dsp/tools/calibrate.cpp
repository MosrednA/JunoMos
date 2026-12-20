// The filter's part of the service procedure, run on the model: prints what
// the scope and the counter would show, so the two constants in
// vcf_calibration can be set the way the trimmers are (Service Notes items
// 5-1, 8-1 and 8-2).

#include "junomos/measure.h"
#include "junomos/vcf.h"
#include "junomos/voice.h"

#include <cstdio>
#include <vector>

namespace
{
    constexpr double sampleRate = 192000.0;

    /** The filter oscillating by itself, after it has settled. */
    junomos::Reading selfOscillation (double hz, double resonance, double pitchCorrection)
    {
        junomos::Vcf vcf;
        junomos::Random noise (42);
        const double g = std::tan (junomos::pi * hz / (pitchCorrection * sampleRate)) / junomos::vcfLoop().resonantRatio;

        // Growing out of the noise takes a few hundred cycles.
        const int settle = static_cast<int> (600.0 * sampleRate / hz);
        const int window = static_cast<int> (100.0 * sampleRate / hz);
        std::vector<double> signal;
        signal.reserve (static_cast<size_t> (window));

        for (int n = 0; n < settle + window; ++n)
        {
            const double out = vcf.process (junomos::levels::thermalNoise * noise.bipolar(), g, resonance);

            if (n >= settle)
                signal.push_back (out);
        }

        return junomos::measure (signal, sampleRate);
    }

    /** A 50 % pulse through the wide open filter, resonance at 0. */
    double pulseSwing()
    {
        junomos::Vcf vcf;
        const double g = junomos::Vcf::integratorGain (60000.0, sampleRate);
        const double period = sampleRate / 261.63;
        std::vector<double> signal;

        for (int n = 0; n < static_cast<int> (sampleRate); ++n)
        {
            const double phase = std::fmod (n / period, 1.0);
            const double out = vcf.process (phase < 0.5 ? junomos::levels::pulsePeak : -junomos::levels::pulsePeak, g, 0.0);

            if (n > static_cast<int> (0.5 * sampleRate))
                signal.push_back (out);
        }

        // The swing of the flat tops, without the overshoot of the edges.
        std::sort (signal.begin(), signal.end());
        return signal[signal.size() * 3 / 4] - signal[signal.size() / 4];
    }
}

int main()
{
    const auto& loop = junomos::vcfLoop();
    std::printf ("first stage feedback  %.4f\n", junomos::vcf_circuit::firstStageFeedback);
    std::printf ("feedback              %.4f\n", junomos::vcf_circuit::feedback);
    std::printf ("feed forward          %.4f\n", junomos::vcf_circuit::feedForward);
    std::printf ("resonant ratio        %.5f\n", loop.resonantRatio);
    std::printf ("critical resonance    %.4f\n", loop.criticalResonance);

    const double target = pulseSwing();
    std::printf ("\n5-1  pulse through the open filter: %.4f p-p (the target for 8-1)\n\n", target);

    std::printf ("8-1  resonance   p-p      of target   pitch at 248 Hz set\n");

    for (double resonance = 2.1; resonance <= 3.21; resonance += 0.05)
    {
        const auto reading = selfOscillation (248.0, resonance, 1.0);
        std::printf ("     %.2f        %.4f   %.3f       %.2f Hz  (ratio %.5f)\n",
                     resonance, reading.peakToPeak, reading.peakToPeak / target, reading.hz, reading.hz / 248.0);
    }

    std::printf ("\nwith the constants as compiled (resonanceAtTen %.3f, selfOscillationPitch %.5f):\n",
                 junomos::vcf_calibration::resonanceAtTen, junomos::vcf_calibration::selfOscillationPitch);

    for (double hz : { 31.0, 248.0, 992.0, 3968.0, 15872.0, 30000.0 })
    {
        const auto reading = selfOscillation (hz, junomos::vcf_calibration::resonanceAtTen,
                                              junomos::vcf_calibration::selfOscillationPitch);
        std::printf ("     set %8.1f Hz   reads %9.2f Hz (%+.2f cents)   %.4f p-p\n",
                     hz, reading.hz, 1200.0 * std::log2 (reading.hz / hz), reading.peakToPeak);
    }

    return 0;
}
