#include <stdlib.h>

#include "signal_samples.h"

uint8_t* generate_samples(const BitSequence* frame, size_t samples_per_bit)
{
    uint8_t* samples = malloc(frame->bit_count * samples_per_bit);

    for (size_t i = 0; i < frame->bit_count; i++)
    {
        uint8_t bit = (uint8_t)bitseq_get(frame, i);

        for (size_t j = 0; j < samples_per_bit; j++)
        {
            samples[i * samples_per_bit + j] = bit;
        }
    }

    return samples;
}

BitSequence demodulate_bits(const double* received_signal, size_t samples_per_bit, size_t bit_count)
{
    BitSequence bits = bitseq_create(bit_count);
    double threshold = samples_per_bit / 2.0;

    for (size_t i = 0; i < bit_count; i++)
    {
        double sum = 0;

        for (size_t j = 0; j < samples_per_bit; j++)
        {
            sum += received_signal[i * samples_per_bit + j];
        }

        bitseq_set(&bits, i, sum >= threshold);
    }

    return bits;
}
