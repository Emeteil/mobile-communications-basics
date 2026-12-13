#pragma once

#include <stddef.h>

typedef struct
{
    double* amplitudes;
    size_t bin_count;
} Spectrum;

Spectrum calculate_spectrum(const double* signal, size_t sample_count);
