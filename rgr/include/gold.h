#pragma once

#include "bit_sequence.h"

typedef struct
{
    BitSequence feedback_mask;
} GoldPolynomial;

void polynomial_free(GoldPolynomial* poly);

BitSequence generate_gold(const GoldPolynomial* poly_x, const GoldPolynomial* poly_y, const BitSequence* initial_x,
    const BitSequence* initial_y,
    size_t bit_count);
