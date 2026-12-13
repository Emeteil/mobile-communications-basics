#pragma once

#include "bit_sequence.h"

typedef struct
{
    uint8_t mask;
    size_t degree;
} CrcPolynomial;

uint8_t crc_remainder(const CrcPolynomial* poly, const BitSequence* packet);

BitSequence generate_crc(const CrcPolynomial* poly, const BitSequence* data);

void check_single_bit_errors(const CrcPolynomial* poly, BitSequence* packet);
