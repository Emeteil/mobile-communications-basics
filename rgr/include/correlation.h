#pragma once

#include "bit_sequence.h"

double bitseq_correlation(const BitSequence* a, const BitSequence* b);

void print_autocorrelation_table(const BitSequence* seq);

void print_crosscorrelation_table(const BitSequence* a, const BitSequence* b);

bool check_balance(const BitSequence* seq);

bool check_runs(const BitSequence* seq);

bool check_autocorrelation(const BitSequence* seq, double threshold);

size_t find_sync_position(const double* received_signal, const BitSequence* gold_seq,
    size_t samples_per_bit, size_t max_shift);
