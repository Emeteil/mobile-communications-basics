#pragma once

#include "bit_sequence.h"

uint8_t* generate_samples(const BitSequence* frame, size_t samples_per_bit);

BitSequence demodulate_bits(const double* received_signal, size_t samples_per_bit, size_t bit_count);
