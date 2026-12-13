#pragma once

#include "bit_sequence.h"
#include "spectrum.h"

void plot_bit_sequence(const BitSequence* sequence, const char* title);

void plot_samples(const uint8_t* samples, size_t count, const char* title);

void plot_signal(const double* signal, size_t count, const char* title);

void plot_spectra(const Spectrum* transmitted, const Spectrum* received, const size_t* samples_per_symbol);

void plot_error_rates(const double* noise_levels, size_t count, const size_t* samples_per_symbol,
    const double* const* ber, const double* const* bler);
