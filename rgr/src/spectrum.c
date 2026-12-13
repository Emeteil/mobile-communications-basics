#include <math.h>
#include <stdlib.h>

#include "spectrum.h"

Spectrum calculate_spectrum(const double* signal, size_t sample_count)
{
    double* cosine = malloc(sample_count * sizeof(double));
    double* sine = malloc(sample_count * sizeof(double));
    double angle_step = -2 * acos(-1.0) / sample_count;

    for (size_t i = 0; i < sample_count; i++)
    {
        cosine[i] = cos(angle_step * i);
        sine[i] = sin(angle_step * i);
    }

    Spectrum spectrum = {0};
    spectrum.bin_count = sample_count / 2 + 1;
    spectrum.amplitudes = malloc(spectrum.bin_count * sizeof(double));

    for (size_t k = 0; k < spectrum.bin_count; k++)
    {
        double real = 0;
        double imaginary = 0;
        size_t phase = 0;

        for (size_t n = 0; n < sample_count; n++)
        {
            real += signal[n] * cosine[phase];
            imaginary += signal[n] * sine[phase];

            phase += k;
            if (phase >= sample_count)
                phase -= sample_count;
        }

        double amplitude = hypot(real, imaginary) / sample_count;

        if (k != 0 && 2 * k != sample_count)
            amplitude *= 2;

        spectrum.amplitudes[k] = amplitude;
    }

    free(sine);
    free(cosine);

    return spectrum;
}
